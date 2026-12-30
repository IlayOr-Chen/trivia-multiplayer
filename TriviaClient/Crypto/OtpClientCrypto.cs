using System;

namespace TriviaClient.Crypto
{
    /// <summary>
    /// Client-side One-Time Pad (OTP) XOR cipher mirroring the v5.0.0 server algorithm.
    /// </summary>
    public sealed class OtpClientCrypto : IClientCryptoAlgorithm
    {
        private readonly byte[] _key;

        /// <inheritdoc />
        public string AlgorithmName => "OTP-XOR";

        /// <summary>
        /// Initializes the OTP cipher with a pad at least as long as any message to encrypt.
        /// </summary>
        /// <param name="key">Random key pad bytes.</param>
        public OtpClientCrypto(byte[] key)
        {
            if (key == null || key.Length == 0)
            {
                throw new ArgumentException("OTP key must not be empty.", nameof(key));
            }
            _key = (byte[])key.Clone();
        }

        /// <inheritdoc />
        public byte[] Encrypt(byte[] plaintext) => XorBytes(plaintext);

        /// <inheritdoc />
        public byte[] Decrypt(byte[] ciphertext) => XorBytes(ciphertext);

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
