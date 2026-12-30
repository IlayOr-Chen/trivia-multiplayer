using System;

namespace TriviaClient
{
    /// <summary>
    /// Centralized networking, framing, timing, and opcode constants matching the C++ Trivia server.
    /// </summary>
    public static class ProtocolConstants
    {
        public const string DefaultServerIp = "127.0.0.1";
        public const int DefaultServerPort = 5732;
        public const int HeaderSizeBytes = 5;
        public const int MaxPacketSizeBytes = 1048576;

        public const int StatusOk = 1;
        public const int StatusFail = 0;
        public const int TimeoutAnswerId = 0;

        public const int LobbyRefreshIntervalMs = 3000;
        public const int HeadToHeadPollIntervalMs = 1000;
        public const int HeadToHeadCountdownSeconds = 5;
        public const int ResultsPollIntervalMs = 1500;
        public const int AnswerFeedbackDelayMs = 700;
    }

    /// <summary>
    /// Binary protocol request opcodes sent by the client.
    /// </summary>
    public enum RequestCode : byte
    {
        KeyExchangeInit = 5,
        SessionKey = 7,
        Logout = 10,
        GetRooms = 20,
        GetPlayersInRoom = 30,
        GetHighScore = 40,
        GetPersonalStats = 50,
        JoinRoom = 60,
        CreateRoom = 70,
        CloseRoom = 80,
        StartGame = 90,
        GetRoomState = 100,
        LeaveRoom = 110,
        LeaveGame = 120,
        GetQuestion = 130,
        SubmitAnswer = 140,
        SignUp = 150,
        GetGameResults = 160,
        AddQuestion = 170,
        JoinHeadToHead = 180,
        Login = 200
    }

    /// <summary>
    /// Binary protocol response opcodes returned by the server.
    /// </summary>
    public enum ResponseCode : byte
    {
        KeyExchangeResponse = 6,
        SessionKeyAck = 8,
        Logout = 11,
        GetRooms = 21,
        GetPlayersInRoom = 31,
        GetHighScore = 41,
        GetPersonalStats = 51,
        JoinRoom = 61,
        CreateRoom = 71,
        CloseRoom = 81,
        StartGame = 91,
        GetRoomState = 101,
        LeaveRoom = 111,
        LeaveGame = 121,
        GetQuestion = 131,
        SubmitAnswer = 141,
        SignUp = 151,
        GetGameResults = 161,
        AddQuestion = 171,
        JoinHeadToHead = 181,
        Login = 201,
        Error = 250
    }

    /// <summary>
    /// Immutable container holding a decoded server response frame.
    /// </summary>
    public sealed class ServerPacket
    {
        /// <summary>Response opcode identifying the payload schema.</summary>
        public ResponseCode Code { get; }

        /// <summary>Decoded UTF-8 JSON payload text.</summary>
        public string Payload { get; }

        /// <summary>Raw payload bytes after optional decryption.</summary>
        public byte[] RawPayload { get; }

        /// <summary>
        /// Constructs a ServerPacket from its parsed response code and payload buffers.
        /// </summary>
        /// <param name="code">Server response opcode.</param>
        /// <param name="rawPayload">Raw decrypted payload bytes.</param>
        /// <param name="payload">UTF-8 decoded JSON string.</param>
        public ServerPacket(ResponseCode code, byte[] rawPayload, string payload)
        {
            Code = code;
            RawPayload = rawPayload;
            Payload = payload;
        }
    }
}
