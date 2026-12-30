using System;
using System.Security.Cryptography;

namespace TriviaClient.Crypto
{
    /// <summary>
    /// Client-side RSA-2048 OAEP-SHA256 wrapper using .NET System.Security.Cryptography.RSA (v5.0.1).
    ///
    /// Imports the server's public key (Modulus + Exponent) during the session handshake
    /// to securely encrypt the freshly generated AES-256 session key.
    /// </summary>
    public sealed class RsaClientCrypto : IClientCryptoAlgorithm, IDisposable
    {
        private readonly RSA _rsa;

        /// <inheritdoc />
        public string AlgorithmName => "RSA-2048-OAEP-SHA256";

        /// <summary>
        /// Initializes an RSA encryptor from the server's Base64-encoded public modulus and exponent.
        /// </summary>
        /// <param name="modulusBase64">Base64-encoded RSA modulus (big-endian).</param>
        /// <param name="exponentBase64">Base64-encoded RSA public exponent (big-endian).</param>
        public RsaClientCrypto(string modulusBase64, string exponentBase64)
        {
            _rsa = RSA.Create();
            _rsa.ImportParameters(new RSAParameters
            {
                Modulus = Convert.FromBase64String(modulusBase64),
                Exponent = Convert.FromBase64String(exponentBase64)
            });
        }

        /// <inheritdoc />
        public byte[] Encrypt(byte[] plaintext)
        {
            return _rsa.Encrypt(plaintext, RSAEncryptionPadding.OaepSHA256);
        }

        /// <inheritdoc />
        public byte[] Decrypt(byte[] ciphertext)
        {
            return _rsa.Decrypt(ciphertext, RSAEncryptionPadding.OaepSHA256);
        }

        /// <summary>Releases underlying RSA cryptographic resources.</summary>
        public void Dispose()
        {
            _rsa.Dispose();
        }
    }
}
