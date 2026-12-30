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

        /// <summary>Gets the algorithm identifier ("RSA-2048-OAEP-SHA256").</summary>
        public string AlgorithmName => "RSA-2048-OAEP-SHA256";

        /// <summary>
        /// Initializes an RSA encryptor from the server's Base64-encoded public modulus and exponent.
        /// </summary>
        /// <param name="modulusBase64">Base64-encoded RSA modulus (big-endian unsigned integer).</param>
        /// <param name="exponentBase64">Base64-encoded RSA public exponent (big-endian unsigned integer).</param>
        public RsaClientCrypto(string modulusBase64, string exponentBase64)
        {
            _rsa = RSA.Create();
            _rsa.ImportParameters(new RSAParameters
            {
                Modulus = Convert.FromBase64String(modulusBase64),
                Exponent = Convert.FromBase64String(exponentBase64)
            });
        }

        /// <summary>
        /// Encrypts a short secret (such as a 32-byte AES key) using RSA-OAEP-SHA256.
        /// </summary>
        /// <param name="plaintext">Raw bytes to encrypt.</param>
        /// <returns>256-byte RSA ciphertext block matching Windows CNG BCRYPT_PAD_OAEP (SHA-256).</returns>
        public byte[] Encrypt(byte[] plaintext)
        {
            return _rsa.Encrypt(plaintext, RSAEncryptionPadding.OaepSHA256);
        }

        /// <summary>
        /// Decrypts an RSA-OAEP-SHA256 ciphertext block when a private key is loaded.
        /// </summary>
        /// <param name="ciphertext">Encrypted RSA block.</param>
        /// <returns>Recovered plaintext bytes.</returns>
        public byte[] Decrypt(byte[] ciphertext)
        {
            return _rsa.Decrypt(ciphertext, RSAEncryptionPadding.OaepSHA256);
        }

        /// <summary>Releases underlying native RSA cryptographic handles.</summary>
        public void Dispose()
        {
            _rsa.Dispose();
        }
    }
}
