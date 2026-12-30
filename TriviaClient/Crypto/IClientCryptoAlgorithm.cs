namespace TriviaClient.Crypto
{
    /// <summary>
    /// Client-side cryptographic interface mirroring the server's ICryptoAlgorithm (v5.0.0/v5.0.1).
    /// </summary>
    public interface IClientCryptoAlgorithm
    {
        /// <summary>Gets the human-readable algorithm identifier (e.g., "AES-256-CBC").</summary>
        string AlgorithmName { get; }

        /// <summary>Encrypts raw plaintext bytes into ciphertext bytes.</summary>
        /// <param name="plaintext">Unencrypted byte array.</param>
        /// <returns>Encrypted ciphertext byte array.</returns>
        byte[] Encrypt(byte[] plaintext);

        /// <summary>Decrypts ciphertext bytes back into the original plaintext.</summary>
        /// <param name="ciphertext">Encrypted byte array produced by Encrypt().</param>
        /// <returns>Original plaintext byte array.</returns>
        byte[] Decrypt(byte[] ciphertext);
    }
}
