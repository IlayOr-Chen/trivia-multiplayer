using System;
using System.IO;
using System.Net.Sockets;
using System.Text;

namespace TriviaClient
{
    /// <summary>
    /// Thread-safe TCP client managing binary packet framing with the C++ Trivia server.
    ///
    /// Wire format: [1-byte opcode][4-byte big-endian payload length][N-byte payload].
    /// </summary>
    public sealed class NetworkClient : IDisposable
    {
        private static readonly Lazy<NetworkClient> s_instance =
            new Lazy<NetworkClient>(() => new NetworkClient());

        private readonly object _syncLock = new object();
        private TcpClient? _tcpClient;
        private NetworkStream? _stream;

        /// <summary>
        /// Gets the singleton NetworkClient instance shared across all WPF windows.
        /// </summary>
        public static NetworkClient Instance => s_instance.Value;

        /// <summary>
        /// Indicates whether an active TCP connection to the server is open.
        /// </summary>
        public bool IsConnected => _tcpClient != null && _tcpClient.Connected && _stream != null;

        private NetworkClient()
        {
        }

        /// <summary>
        /// Establishes a TCP connection to the Trivia server.
        /// </summary>
        /// <param name="host">Server IP address or hostname.</param>
        /// <param name="port">Server TCP port.</param>
        public void Connect(string host = ProtocolConstants.DefaultServerIp, int port = ProtocolConstants.DefaultServerPort)
        {
            lock (_syncLock)
            {
                DisconnectInternal();
                _tcpClient = new TcpClient();
                _tcpClient.Connect(host, port);
                _stream = _tcpClient.GetStream();
            }
        }

        /// <summary>
        /// Sends a framed binary request and synchronously awaits the matching server response frame.
        /// </summary>
        /// <param name="code">Protocol request opcode.</param>
        /// <param name="jsonPayload">UTF-8 JSON payload string (may be empty).</param>
        /// <returns>Parsed ServerPacket containing the response code and payload.</returns>
        public ServerPacket SendAndReceive(RequestCode code, string jsonPayload = "")
        {
            lock (_syncLock)
            {
                if (_stream == null)
                {
                    throw new InvalidOperationException("Not connected to the Trivia server.");
                }

                byte[] payloadBytes = Encoding.UTF8.GetBytes(jsonPayload);
                byte[] frame = BuildFrame((byte)code, payloadBytes);

                _stream.Write(frame, 0, frame.Length);
                _stream.Flush();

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

                string responseJson = Encoding.UTF8.GetString(responseRaw);
                return new ServerPacket(responseCode, responseRaw, responseJson);
            }
        }

        /// <summary>
        /// Closes the active TCP connection cleanly.
        /// </summary>
        public void Disconnect()
        {
            lock (_syncLock)
            {
                DisconnectInternal();
            }
        }

        /// <summary>
        /// Releases all managed socket resources.
        /// </summary>
        public void Dispose()
        {
            Disconnect();
        }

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
            }
        }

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
