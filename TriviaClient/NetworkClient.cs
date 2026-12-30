using System;
using System.IO;
using System.Net.Sockets;
using System.Text;
using Newtonsoft.Json;
using TriviaClient.Crypto;

namespace TriviaClient
{
    /// <summary>
    /// Thread-safe TCP client managing binary framing and hybrid RSA-2048 + AES-256-CBC
    /// session encryption with the C++ Trivia server.
    ///
    /// Wire format: [1-byte opcode][4-byte big-endian payload length][N-byte payload].
    /// </summary>
    public sealed class NetworkClient : IDisposable
    {
        /// <summary>DTO for server RSA public key handshake response (opcode 6).</summary>
        private sealed class KeyExchangeResponseDto
        {
            public string algorithm { get; set; } = string.Empty;
            public string modulus { get; set; } = string.Empty;
            public string exponent { get; set; } = string.Empty;
        }

        /// <summary>DTO for server session key acknowledgement (opcode 8).</summary>
        private sealed class SessionKeyAckDto
        {
            public int status { get; set; }
            public string cipher { get; set; } = string.Empty;
        }

        private static readonly Lazy<NetworkClient> s_instance =
            new Lazy<NetworkClient>(() => new NetworkClient());

        private readonly object _syncLock = new object();
        private TcpClient? _tcpClient;
        private NetworkStream? _stream;
        private IClientCryptoAlgorithm? _sessionCipher;

        /// <summary>Gets the singleton NetworkClient instance shared across all WPF windows.</summary>
        public static NetworkClient Instance => s_instance.Value;

        /// <summary>Indicates whether an active TCP connection to the server is open.</summary>
        public bool IsConnected => _tcpClient != null && _tcpClient.Connected && _stream != null;

        /// <summary>Describes the active transport security mode for the status footer.</summary>
        public string ActiveSecurityDescription =>
            _sessionCipher != null
                ? $"Security: RSA-2048 Key Exchange + {_sessionCipher.AlgorithmName}"
                : "Security: Unencrypted Binary TCP";

        /// <summary>Private constructor enforcing the Lazy singleton pattern.</summary>
        private NetworkClient()
        {
        }

        /// <summary>
        /// Establishes a TCP connection to the server and performs the hybrid RSA-2048 + AES-256-CBC handshake.
        /// </summary>
        /// <param name="host">Server IP address or hostname.</param>
        /// <param name="port">Server TCP port.</param>
        /// <param name="enableEncryption">When true, negotiates a per-session AES-256-CBC key via RSA-2048.</param>
        public void Connect(
            string host = ProtocolConstants.DefaultServerIp,
            int port = ProtocolConstants.DefaultServerPort,
            bool enableEncryption = true)
        {
            lock (_syncLock)
            {
                DisconnectInternal();
                _tcpClient = new TcpClient();
                _tcpClient.Connect(host, port);
                _stream = _tcpClient.GetStream();

                if (enableEncryption)
                {
                    PerformEncryptedHandshakeLocked();
                }
            }
        }

        /// <summary>
        /// Sends a framed binary request (encrypted when a session cipher is active)
        /// and synchronously awaits and decrypts the server response frame.
        /// </summary>
        /// <param name="code">Protocol request opcode.</param>
        /// <param name="jsonPayload">UTF-8 JSON payload string (may be empty for header-only requests).</param>
        /// <returns>Parsed ServerPacket containing the response code and decrypted JSON payload.</returns>
        public ServerPacket SendAndReceive(RequestCode code, string jsonPayload = "")
        {
            // Serialize concurrent calls from UI clicks and background polling timers on the single TCP stream.
            lock (_syncLock)
            {
                return SendAndReceiveLocked(code, jsonPayload, useEncryption: _sessionCipher != null);
            }
        }

        /// <summary>Closes the active TCP connection and clears session encryption state.</summary>
        public void Disconnect()
        {
            lock (_syncLock)
            {
                DisconnectInternal();
            }
        }

        /// <summary>Releases all managed socket resources.</summary>
        public void Dispose()
        {
            Disconnect();
        }

        /// <summary>
        /// Executes the two-step hybrid cryptographic handshake while _syncLock is held:
        /// 1) Requests the server's RSA-2048 public key (KEY_EXCHANGE_INIT).
        /// 2) Generates a fresh 256-bit AES key, encrypts it with RSA-OAEP-SHA256, and activates AES-256-CBC.
        /// </summary>
        private void PerformEncryptedHandshakeLocked()
        {
            // Step 1: Retrieve server's RSA-2048 public modulus and exponent in plaintext.
            ServerPacket pubKeyPacket = SendAndReceiveLocked(RequestCode.KeyExchangeInit, string.Empty, useEncryption: false);
            if (pubKeyPacket.Code != ResponseCode.KeyExchangeResponse)
            {
                throw new IOException("Server declined RSA key exchange.");
            }

            KeyExchangeResponseDto keyDto = JsonResponseDeserializer.Deserialize<KeyExchangeResponseDto>(pubKeyPacket.Payload);

            // Step 2: Generate an ephemeral 32-byte (256-bit) AES session key unique to this connection.
            byte[] aesSessionKey = AesClientCrypto.GenerateSessionKey();

            // Step 3: Encrypt the AES session key with the server's public key so only the server can read it.
            byte[] encryptedSessionKey;
            using (var rsa = new RsaClientCrypto(keyDto.modulus, keyDto.exponent))
            {
                encryptedSessionKey = rsa.Encrypt(aesSessionKey);
            }

            string sessionKeyJson = JsonConvert.SerializeObject(new
            {
                encryptedKey = Convert.ToBase64String(encryptedSessionKey)
            });

            // Step 4: Send the encrypted key and wait for the server's SESSION_KEY_ACK confirmation.
            ServerPacket ackPacket = SendAndReceiveLocked(RequestCode.SessionKey, sessionKeyJson, useEncryption: false);
            if (ackPacket.Code != ResponseCode.SessionKeyAck)
            {
                ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(ackPacket.Payload);
                throw new IOException($"Session key negotiation failed: {err.message}");
            }

            SessionKeyAckDto ackDto = JsonResponseDeserializer.Deserialize<SessionKeyAckDto>(ackPacket.Payload);
            if (ackDto.status != ProtocolConstants.StatusOk)
            {
                throw new IOException("Server rejected negotiated AES session key.");
            }

            // Activate AES-256-CBC for all subsequent request/response frames on this connection.
            _sessionCipher = new AesClientCrypto(aesSessionKey);
        }

        /// <summary>
        /// Performs one locked request/response round-trip with optional payload encryption.
        /// </summary>
        /// <param name="code">Outgoing request opcode.</param>
        /// <param name="jsonPayload">Plaintext UTF-8 JSON request body.</param>
        /// <param name="useEncryption">True to encrypt outgoing payload and decrypt incoming payload.</param>
        /// <returns>Decoded ServerPacket from the server.</returns>
        private ServerPacket SendAndReceiveLocked(RequestCode code, string jsonPayload, bool useEncryption)
        {
            if (_stream == null)
            {
                throw new InvalidOperationException("Not connected to the Trivia server.");
            }

            byte[] payloadBytes = Encoding.UTF8.GetBytes(jsonPayload);
            if (useEncryption && _sessionCipher != null && payloadBytes.Length > 0)
            {
                payloadBytes = _sessionCipher.Encrypt(payloadBytes);
            }

            byte[] frame = BuildFrame((byte)code, payloadBytes);
            _stream.Write(frame, 0, frame.Length);
            _stream.Flush();

            // Read 5-byte binary response header: [1B opcode][4B big-endian length].
            byte[] header = ReadExact(_stream, ProtocolConstants.HeaderSizeBytes);
            ResponseCode responseCode = (ResponseCode)header[0];
            int payloadLength =
                (header[1] << 24) |
                (header[2] << 16) |
                (header[3] << 8) |
                header[4];

            if (payloadLength < 0 || payloadLength > ProtocolConstants.MaxPacketSizeBytes)
            {
                throw new IOException($"Server returned invalid packet length: {payloadLength}");
            }

            byte[] responseRaw = payloadLength > 0
                ? ReadExact(_stream, payloadLength)
                : Array.Empty<byte>();

            // Decrypt response ciphertext if session encryption is enabled.
            byte[] decryptedBytes = (useEncryption && _sessionCipher != null && responseRaw.Length > 0)
                ? _sessionCipher.Decrypt(responseRaw)
                : responseRaw;

            string responseJson = Encoding.UTF8.GetString(decryptedBytes);
            return new ServerPacket(responseCode, decryptedBytes, responseJson);
        }

        /// <summary>
        /// Closes stream/socket handles and resets session cipher state (caller must hold _syncLock).
        /// </summary>
        private void DisconnectInternal()
        {
            try
            {
                _stream?.Close();
                _tcpClient?.Close();
            }
            catch
            {
                // Ignore socket errors during shutdown cleanup.
            }
            finally
            {
                _stream = null;
                _tcpClient = null;
                _sessionCipher = null;
            }
        }

        /// <summary>
        /// Builds a binary protocol frame: [1-byte opcode][4-byte big-endian length][payload bytes].
        /// </summary>
        /// <param name="code">1-byte protocol opcode.</param>
        /// <param name="payload">Raw payload bytes (UTF-8 JSON or encrypted ciphertext).</param>
        /// <returns>Complete framed byte array ready for socket transmission.</returns>
        private static byte[] BuildFrame(byte code, byte[] payload)
        {
            byte[] frame = new byte[ProtocolConstants.HeaderSizeBytes + payload.Length];
            int length = payload.Length;

            frame[0] = code;
            frame[1] = (byte)((length >> 24) & 0xFF);
            frame[2] = (byte)((length >> 16) & 0xFF);
            frame[3] = (byte)((length >> 8) & 0xFF);
            frame[4] = (byte)(length & 0xFF);

            if (payload.Length > 0)
            {
                Buffer.BlockCopy(payload, 0, frame, ProtocolConstants.HeaderSizeBytes, payload.Length);
            }

            return frame;
        }

        /// <summary>
        /// Reads exactly <paramref name="length"/> bytes from a TCP stream, handling fragmented reads.
        /// </summary>
        /// <param name="stream">Connected network stream.</param>
        /// <param name="length">Exact number of bytes required.</param>
        /// <returns>Byte array of length <paramref name="length"/>.</returns>
        private static byte[] ReadExact(NetworkStream stream, int length)
        {
            byte[] buffer = new byte[length];
            int totalRead = 0;

            while (totalRead < length)
            {
                int bytesRead = stream.Read(buffer, totalRead, length - totalRead);
                if (bytesRead <= 0)
                {
                    throw new IOException("Connection to server was closed unexpectedly.");
                }
                totalRead += bytesRead;
            }

            return buffer;
        }
    }
}
