using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using System.Windows.Threading;


namespace TriviaClient
{
    /// <summary>
    /// Interaction logic for Room.xaml
    /// </summary>
    public partial class Room : Window
    {
        private bool isAdmin = false;
        private bool roomClosed = false;

        public Room(int roomId, string loggedUsername)
        {
            InitializeComponent();
            showLoggedUser.Content = loggedUsername;

            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetRoomsRequest());
            GetRoomsResponse gerRoomsRes = JsonResponseDeserializer.DeserializeGetRoomsResponse(data);

            List<RoomData> rooms = gerRoomsRes.rooms;

            foreach(RoomData roomData in rooms)
            {
                if(roomData.id == roomId)
                {
                    handleRoom(roomId, roomData.name, roomData.maxPlayers, roomData.numOfQuestionsInGame, roomData.timePerQuestion);
                }
            }
        }
        public Room(string roomName, int maxPlayers, int numOfQuestions, int timePerQuestion, bool isAdmin, string loggedUsername)
        {
            int i = 0;

            InitializeComponent();
            showLoggedUser.Content = loggedUsername;
            this.isAdmin = isAdmin;

            // find the room id:
            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetRoomsRequest());
            GetRoomsResponse gerRoomsRes = JsonResponseDeserializer.DeserializeGetRoomsResponse(data); 

            List<RoomData> rooms = gerRoomsRes.rooms;

            int roomId = rooms[rooms.Count - 1].id;

            handleRoom(roomId, roomName, maxPlayers, numOfQuestions, timePerQuestion);
        }

        private void handleRoom(int roomId, string roomName, int maxPlayers, int numOfQuestions, int timePerQuestion)
        {
            GetPlayersInRoomRequest req = new GetPlayersInRoomRequest
            {
                roomId = roomId
            };

            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetPlayersRequest(req));
            GetPlayersInRoomResponse getPlayesrRes = JsonResponseDeserializer.DeserializeGetPlayersInRoomResponse(data);

            LoadRoomData(roomName, maxPlayers, numOfQuestions, timePerQuestion, getPlayesrRes.players);
        }

        private void LoadRoomData(string roomName, int maxPlayers, int numOfQuestions, int timePerQuestion, List<string> players)
        {
            RoomTitle.Content = $"You are connected to room {roomName}";
            RoomDetails.Content = $"max_number_players: {maxPlayers}, number_of_questions: {numOfQuestions}, time_per_question: {timePerQuestion}";

            PlayersListBox.ItemsSource = players;

            if (isAdmin)
            {
                AdminButtons.Visibility = Visibility.Visible;
                btnLeaveRoom.Visibility = Visibility.Collapsed;
            }
            else
            {
                AdminButtons.Visibility = Visibility.Collapsed;
                btnLeaveRoom.Visibility = Visibility.Visible;
            }
        }

        private void btnStartGame_Click(object sender, RoutedEventArgs e)
        {
            
        }

        private void btnCloseRoom_Click(object sender, RoutedEventArgs e)
        {
            roomClosed = true; // handle
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }

        private void btnLeaveRoom_Click(object sender, RoutedEventArgs e)
        {
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }
    }
}
