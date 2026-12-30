using System;

namespace TriviaClient.Crypto
{
    /// <summary>
    /// Client-side One-Time Pad (OTP) XOR cipher mirroring the v5.0.0 server algorithm.
    /// </summary>
    public sealed class OtpClientCrypto : IClientCryptoAlgorithm
    {
        private readonly byte[] _key;

        /// <summary>Gets the algorithm identifier ("OTP-XOR").</summary>
        public string AlgorithmName => "OTP-XOR";

        /// <summary>
        /// Initializes the OTP cipher with a pad at least as long as any message to encrypt.
        /// </summary>
        /// <param name="key">Cryptographically random key pad bytes.</param>
        public OtpClientCrypto(byte[] key)
        {
            if (key == null || key.Length == 0)
            {
                throw new ArgumentException("OTP key must not be empty.", nameof(key));
            }
            _key = (byte[])key.Clone();
        }

        /// <summary>
        /// Encrypts <paramref name="plaintext"/> by XORing each byte with the OTP key pad.
        /// </summary>
        /// <param name="plaintext">Raw plaintext bytes.</param>
        /// <returns>XOR-encrypted ciphertext bytes.</returns>
        public byte[] Encrypt(byte[] plaintext) => XorBytes(plaintext);

        /// <summary>
        /// Decrypts <paramref name="ciphertext"/> by applying the inverse XOR operation with the same pad.
        /// </summary>
        /// <param name="ciphertext">Ciphertext bytes produced by Encrypt().</param>
        /// <returns>Original plaintext bytes.</returns>
        public byte[] Decrypt(byte[] ciphertext) => XorBytes(ciphertext);

        /// <summary>
        /// Applies byte-by-byte XOR between <paramref name="input"/> and the internal key pad.
        /// </summary>
        /// <param name="input">Plaintext or ciphertext byte array.</param>
        /// <returns>Transformed byte array of identical length.</returns>
        private byte[] XorBytes(byte[] input)
        {
            if (input.Length > _key.Length)
            {
                throw new ArgumentException("Message length exceeds OTP key length.", nameof(input));
            }

            byte[] output = new byte[input.Length];
            for (int i = 0; i < input.Length; i++)
            {
                output[i] = (byte)(input[i] ^ _key[i]);
            }
            return output;
        }
    }
}
