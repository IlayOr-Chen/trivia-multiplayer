using System;
using System.IO;
using System.Security.Cryptography;

namespace TriviaClient.Crypto
{
    /// <summary>
    /// Client-side AES-256-CBC cipher using .NET System.Security.Cryptography.Aes (v5.0.1).
    ///
    /// Wire format: [16-byte random IV][PKCS#7-padded AES-256-CBC ciphertext],
    /// matching the C++ Windows CNG AESCryptoAlgorithm byte-for-byte.
    /// </summary>
    public sealed class AesClientCrypto : IClientCryptoAlgorithm
    {
        public const int KeySizeBytes = 32; // 256 bits
        public const int IvSizeBytes = 16;  // 128 bits

        private readonly byte[] _key;

        /// <inheritdoc />
        public string AlgorithmName => "AES-256-CBC";

        /// <summary>
        /// Initializes AES-256-CBC with a 32-byte symmetric key.
        /// </summary>
        /// <param name="key">32-byte AES-256 session key.</param>
        public AesClientCrypto(byte[] key)
        {
            if (key == null || key.Length != KeySizeBytes)
            {
                throw new ArgumentException("AES-256 requires a 32-byte key.", nameof(key));
            }

            _key = (byte[])key.Clone();
        }

        /// <summary>
        /// Generates a fresh cryptographically secure 256-bit (32-byte) AES session key.
        /// </summary>
        public static byte[] GenerateSessionKey()
        {
            return RandomNumberGenerator.GetBytes(KeySizeBytes);
        }

        /// <inheritdoc />
        public byte[] Encrypt(byte[] plaintext)
        {
            byte[] iv = RandomNumberGenerator.GetBytes(IvSizeBytes);

            using Aes aes = Aes.Create();
            aes.KeySize = KeySizeBytes * 8;
            aes.Mode = CipherMode.CBC;
            aes.Padding = PaddingMode.PKCS7;
            aes.Key = _key;
            aes.IV = iv;

            using var ms = new MemoryStream();
            // Prepend the random 16-byte IV so the server can initialize CBC decryption.
            ms.Write(iv, 0, iv.Length);

            using (var cs = new CryptoStream(ms, aes.CreateEncryptor(), CryptoStreamMode.Write))
            {
                cs.Write(plaintext, 0, plaintext.Length);
                cs.FlushFinalBlock();
            }

            return ms.ToArray();
        }

        /// <inheritdoc />
        public byte[] Decrypt(byte[] ciphertext)
        {
            if (ciphertext == null || ciphertext.Length < IvSizeBytes * 2)
            {
                throw new ArgumentException("AES ciphertext is too short.", nameof(ciphertext));
            }

            byte[] iv = new byte[IvSizeBytes];
            Buffer.BlockCopy(ciphertext, 0, iv, 0, IvSizeBytes);

            using Aes aes = Aes.Create();
            aes.KeySize = KeySizeBytes * 8;
            aes.Mode = CipherMode.CBC;
            aes.Padding = PaddingMode.PKCS7;
            aes.Key = _key;
            aes.IV = iv;

            using var inputMs = new MemoryStream(ciphertext, IvSizeBytes, ciphertext.Length - IvSizeBytes);
            using var cs = new CryptoStream(inputMs, aes.CreateDecryptor(), CryptoStreamMode.Read);
            using var outputMs = new MemoryStream();
            cs.CopyTo(outputMs);
            return outputMs.ToArray();
        }
    }
}
