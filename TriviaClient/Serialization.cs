using Newtonsoft.Json;

namespace TriviaClient
{
    /// <summary>Request payload for user login.</summary>
    public sealed class LoginRequest
    {
        public string username { get; set; } = string.Empty;
        public string password { get; set; } = string.Empty;
    }

    /// <summary>Request payload for user registration including v1.0.4 profile fields.</summary>
    public sealed class SignUpRequest
    {
        public string username { get; set; } = string.Empty;
        public string password { get; set; } = string.Empty;
        public string email { get; set; } = string.Empty;
        public string address { get; set; } = string.Empty;
        public string phone { get; set; } = string.Empty;
        public string birthDate { get; set; } = string.Empty;
    }

    /// <summary>Request payload to query players inside a specific room.</summary>
    public sealed class GetPlayersInRoomRequest
    {
        public int roomId { get; set; }
    }

    /// <summary>Request payload to join an existing room by ID.</summary>
    public sealed class JoinRoomRequest
    {
        public int roomId { get; set; }
    }

    /// <summary>Request payload to create a new multiplayer room.</summary>
    public sealed class CreateRoomRequest
    {
        public string roomName { get; set; } = string.Empty;
        public int maxUsers { get; set; }
        public int questionCount { get; set; }
        public int answerTimeout { get; set; }
    }

    /// <summary>Request payload to submit an answer during gameplay (v4.0.0).</summary>
    public sealed class SubmitAnswerRequest
    {
        public int answerId { get; set; }
    }

    /// <summary>Request payload to insert a custom trivia question into the server DB (v4.0.1).</summary>
    public sealed class AddQuestionRequest
    {
        public string question { get; set; } = string.Empty;
        public string correctAnswer { get; set; } = string.Empty;
        public string wrongAnswer1 { get; set; } = string.Empty;
        public string wrongAnswer2 { get; set; } = string.Empty;
        public string wrongAnswer3 { get; set; } = string.Empty;
    }

    /// <summary>
    /// Helper class serializing typed client request models into JSON strings.
    /// </summary>
    public static class JsonRequestSerializer
    {
        /// <summary>Serializes any request payload object to a compact JSON string.</summary>
        /// <param name="payload">Request model instance.</param>
        /// <returns>Serialized JSON string.</returns>
        public static string Serialize<T>(T payload)
        {
            return JsonConvert.SerializeObject(payload);
        }
    }
}
