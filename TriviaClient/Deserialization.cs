using System.Collections.Generic;
using Newtonsoft.Json;

namespace TriviaClient
{
    /// <summary>Room metadata returned by the server.</summary>
    public sealed class RoomData
    {
        public int id { get; set; }
        public string name { get; set; } = string.Empty;
        public int maxPlayers { get; set; }
        public int numOfQuestionsInGame { get; set; }
        public int timePerQuestion { get; set; }
        public int isActive { get; set; }

        /// <summary>Formatted single-line summary for room list display.</summary>
        public string DisplayLabel =>
            $"{name}   |   Max: {maxPlayers} players   |   {numOfQuestionsInGame} Qs ({timePerQuestion}s)";
    }

    /// <summary>Generic status-only response returned by action endpoints.</summary>
    public sealed class StatusResponse
    {
        public int status { get; set; }
    }

    /// <summary>Error response returned when a server operation fails.</summary>
    public sealed class ErrorResponse
    {
        public string message { get; set; } = "An unexpected error occurred.";
    }

    /// <summary>Response listing open public rooms.</summary>
    public sealed class GetRoomsResponse
    {
        public int status { get; set; }
        public List<RoomData> rooms { get; set; } = new List<RoomData>();
    }

    /// <summary>Response listing players currently in a room.</summary>
    public sealed class GetPlayersInRoomResponse
    {
        public int status { get; set; }
        public List<string> players { get; set; } = new List<string>();
    }

    /// <summary>Response carrying alternating username/score leaderboard entries.</summary>
    public sealed class GetHighScoreResponse
    {
        public int status { get; set; }
        public List<string> statistics { get; set; } = new List<string>();
    }

    /// <summary>Response carrying personal statistics strings.</summary>
    public sealed class GetPersonalStatsResponse
    {
        public int status { get; set; }
        public List<string> statistics { get; set; } = new List<string>();
    }

    /// <summary>Response describing live room lobby state.</summary>
    public sealed class GetRoomStateResponse
    {
        public int status { get; set; }
        public string roomName { get; set; } = string.Empty;
        public bool hasGameBegun { get; set; }
        public List<string> players { get; set; } = new List<string>();
        public int maxPlayers { get; set; }
        public int questionCount { get; set; }
        public int answerTimeout { get; set; }
    }

    /// <summary>Response carrying a trivia question and its shuffled answer choices (v4.0.0).</summary>
    public sealed class GetQuestionResponse
    {
        public int status { get; set; }
        public string question { get; set; } = string.Empty;
        public Dictionary<string, string> answers { get; set; } = new Dictionary<string, string>();
    }

    /// <summary>Response confirming answer submission and revealing the correct answer ID (v4.0.0).</summary>
    public sealed class SubmitAnswerResponse
    {
        public int status { get; set; }
        public int correctAnswerId { get; set; }
    }

    /// <summary>Per-player final match result row (v4.0.0).</summary>
    public sealed class PlayerResultRow
    {
        public string username { get; set; } = string.Empty;
        public int correctAnswerCount { get; set; }
        public int wrongAnswerCount { get; set; }
        public float averageAnswerTime { get; set; }
        public int score { get; set; }

        /// <summary>Formatted summary line for the end-of-game leaderboard.</summary>
        public string SummaryText =>
            $"{username,-16} | Correct: {correctAnswerCount} | Wrong: {wrongAnswerCount} | Avg: {averageAnswerTime:F2}s | Score: {score}";
    }

    /// <summary>Response containing ranked game results once all players complete the match (v4.0.0).</summary>
    public sealed class GetGameResultsResponse
    {
        public int status { get; set; }
        public List<PlayerResultRow> results { get; set; } = new List<PlayerResultRow>();
    }

    /// <summary>Response returned when joining 1v1 Head-to-Head matchmaking (v4.0.1).</summary>
    public sealed class JoinHeadToHeadResponse
    {
        public int status { get; set; }
        public int roomId { get; set; }
        public bool isAdmin { get; set; }
        public bool isMatched { get; set; }
    }

    /// <summary>
    /// Helper class deserializing JSON server responses into typed models safely.
    /// </summary>
    public static class JsonResponseDeserializer
    {
        /// <summary>Deserializes a JSON string into type <typeparamref name="T"/>, never returning null.</summary>
        /// <param name="jsonPayload">UTF-8 JSON payload received from the server.</param>
        /// <returns>Deserialized instance or a default-constructed instance if empty.</returns>
        public static T Deserialize<T>(string jsonPayload) where T : new()
        {
            if (string.IsNullOrWhiteSpace(jsonPayload))
            {
                return new T();
            }

            return JsonConvert.DeserializeObject<T>(jsonPayload) ?? new T();
        }
    }
}
