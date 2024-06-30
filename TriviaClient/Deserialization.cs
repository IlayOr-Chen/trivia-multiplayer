using Newtonsoft.Json;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;

namespace TriviaClient
{
    internal class RoomData
    {
        public int id { get; set; }
        public string name { get; set; }
        public int maxPlayers { get; set; }
        public int numOfQuestionsInGame { get; set; }
        public int timePerQuestion { get; set; }
        public int isActive { get; set; }
    }
    internal class LoginResponse
    {
        public int status { get; set; }
    }

    internal class SignUpResponse
    {
        public int status { get; set; }
    }

    internal class ErrorResponse
    {
        public string message { get; set; }
    }

    internal class LogoutResponse
    {
        public int status { get; set; }
    }

    internal class GetRoomsResponse
    {
        public int status { get; set; }
        public List<RoomData> rooms { get; set; }

    }

    internal class GetPlayersInRoomResponse
    {
        public int status { get; set; }
        public List<string> players { get; set; }
    }

    internal class GetHighScoreResponse
    {
        public int status { get; set; }
        public List<string> statistics { get; set; }
    }

    internal class GetPersonalStatsResponse
    {
        public int status { get; set; }
        public List<string> statistics { get; set; }
    }

    internal class JoinRoomResponse
    {
        public int status { get; set; }
    }

    internal class CreateRoomResponse
    {
        public int status { get; set; }
    }

    internal class CloseRoomResponse
    {
        public int status { get; set; }
    }

    internal class StartGameResponse
    {
        public int status { get; set; }
    }

    internal class GetRoomStateResponse
    {
        public int status { get; set; }
        public string roomName { get; set; }
        public bool hasGameBegun { get; set; }
        public List<string> players { get; set; }
        public int maxPlayers { get; set; }
        public int questionCount { get; set; }
        public int answerTimeout {  get; set; }
    }

    internal class LeaveRoomResponse
    {
        public int status { get; set; }
    }

    internal class JsonResponseDeserializer
    {
        public const int CODE_BYTES = 1;
        public const int BYTES_LENGTH = 4;
        public const int NUM_OF_BITS = 8;

        public static int bitsToInt(string bits)
        {
            int result = 0;

            foreach (char bit in bits)
            {
                result = (result << 1) | (bit - '0');
            }

            return result;
        }
        public static string deserializePacket(string buffer)
        {
            string result = "";

            for (int i = 0; i < buffer.Length; i += NUM_OF_BITS)
            {
                string byte_str = buffer.Substring(i, NUM_OF_BITS);
                int byte_value = Convert.ToInt32(byte_str, 2);
                result += (char)byte_value;
            }

            return result;
        }

        public static LoginResponse DeserializeLoginResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<LoginResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static SignUpResponse DeserializeSignupResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<SignUpResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static ErrorResponse DeserializeErrorResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<ErrorResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static LogoutResponse DeserializeLogoutResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<LogoutResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static GetRoomsResponse DeserializeGetRoomsResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<GetRoomsResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static GetPlayersInRoomResponse DeserializeGetPlayersInRoomResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<GetPlayersInRoomResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static GetHighScoreResponse DeserializeGetHighScoreResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<GetHighScoreResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static GetPersonalStatsResponse DeserializeGetPersonalStatsResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<GetPersonalStatsResponse>(deserializePacket(buffer.Substring(40)));
        }
        public static JoinRoomResponse DeserializeJoinRoomResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<JoinRoomResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static CreateRoomResponse DeserializeCreateRoomResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<CreateRoomResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static CloseRoomResponse DeserializeCloseRoomResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<CloseRoomResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static StartGameResponse DeserializeStartGameResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<StartGameResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static GetRoomStateResponse DeserializeGetRoomStateResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<GetRoomStateResponse>(deserializePacket(buffer.Substring(40)));
        }

        public static LeaveRoomResponse DeserializeLeaveRoomResponse(string buffer)
        {
            return JsonConvert.DeserializeObject<LeaveRoomResponse>(deserializePacket(buffer.Substring(40)));
        }
    }
}
