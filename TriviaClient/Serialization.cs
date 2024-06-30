using Newtonsoft.Json;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows;

namespace TriviaClient
{
    internal class LoginRequest
    {
        public string username { get; set; }
        public string password { get; set; }
    }
    internal class SignUpRequest
    {
        public string username { get; set; }
        public string password { get; set; }
        public string email { get; set; }
    }
    internal class GetPlayersInRoomRequest
    {
        public int roomId { get; set; }
    }
    internal class JoinRoomRequest
    {
        public int roomId { get; set; }
    }
    internal class CreateRoomRequest
    {
        public string roomName { get; set; }
        public int maxUsers { get; set; }
        public int questionCount { get; set; }
        public int answerTimeout { get; set; }
    }

    internal class JsonRequestSerializer
    {
        public const int DATA_LENGTH_BYTES = 4;
        public const int NUM_OF_BITS = 8;
        enum Requests
        {
            LOGIN = 200,
            SIGNUP = 150,
            LOGOUT = 10,
            GET_ROOMS = 20,
            GET_PLAYERS_IN_ROOM = 30,
            GET_HIGH_SCORE = 40,
            GET_PERSONAL_STATS = 50,
            JOIN_ROOM = 60,
            CREATE_ROOM = 70,
            CLOSE_ROOM = 80,
            START_GAME = 90,
            GET_ROOM_STATE = 100,
            LEAVE_ROOM = 110
        }

        public static string makePacket(int code, string data)
        {
            int packet_length = data.Length;
            string req = convertToBinary(code, NUM_OF_BITS) + convertToBinary(packet_length, DATA_LENGTH_BYTES * NUM_OF_BITS);

            for (int i = 0; i < data.Length; i++)
            {
                req += convertToBinary(data[i], NUM_OF_BITS);
            }

            return req;
        }

        public static string SerializeLoginRequest(LoginRequest res)
        {
            string jsonString = JsonConvert.SerializeObject(res, Formatting.Indented);
            return makePacket((int)Requests.LOGIN, jsonString);
        }

        public static string SerializeSignupRequest(SignUpRequest res)
        {
            string jsonString = JsonConvert.SerializeObject(res, Formatting.Indented);
            return makePacket((int)Requests.SIGNUP, jsonString);
        }

        public static string SerializeGetPlayersRequest(GetPlayersInRoomRequest res)
        {
            string jsonString = JsonConvert.SerializeObject(res, Formatting.Indented);
            return makePacket((int)Requests.GET_PLAYERS_IN_ROOM, jsonString);
        }

        public static string SerializeJoinRoomRequest(JoinRoomRequest res)
        {
            string jsonString = JsonConvert.SerializeObject(res, Formatting.Indented);
            return makePacket((int)Requests.JOIN_ROOM, jsonString);
        }

        public static string SerializeCreateRoomRequest(CreateRoomRequest res)
        {
            string jsonString = JsonConvert.SerializeObject(res, Formatting.Indented);
            return makePacket((int)Requests.CREATE_ROOM, jsonString);
        }

        public static string SerializeLogoutRequest()
        {
            return makePacket((int)Requests.LOGOUT, string.Empty);
        }

        public static string SerializeGetRoomsRequest()
        {
            return makePacket((int)Requests.GET_ROOMS, string.Empty);
        }

        public static string SerializeGetPersonalStatsRequest()
        {
            return makePacket((int)Requests.GET_PERSONAL_STATS, string.Empty);
        }

        public static string SerializeGetHighScoreRequest()
        {
            return makePacket((int)Requests.GET_HIGH_SCORE, string.Empty);
        }

        public static string SerializeCloseRoomRequest()
        {
            return makePacket((int)Requests.CLOSE_ROOM, string.Empty);
        }
        public static string SerializeStartGameRequest()
        {
            return makePacket((int)Requests.START_GAME, string.Empty);
        }
        public static string SerializeGetRoomStateRequest()
        {
            return makePacket((int)Requests.GET_ROOM_STATE, string.Empty);
        }
        public static string SerializeLeaveRoomRequest()
        {
            return makePacket((int)Requests.LEAVE_ROOM, string.Empty);
        }

        public static string convertToBinary(int num, int bits)
        {
            string result = "";
            for (int i = bits - 1; i >= 0; --i)
            {
                result += ((num >> i) & 1) == 1 ? '1' : '0';
            }
            return result;
        }
    }
}
