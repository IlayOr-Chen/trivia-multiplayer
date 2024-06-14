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

namespace TriviaClient
{
    /// <summary>
    /// Interaction logic for Room.xaml
    /// </summary>
    public partial class Room : Window
    {
        private bool isAdmin = false;
        private bool roomClosed = false;

        public Room(string roomId)
        {
            InitializeComponent();

            handleRoom(roomId);
        }
        public Room(string roomName, int maxPlayers, int numOfQuestions, int timePerQuestion, bool isAdmin)
        {
            int i = 0;

            InitializeComponent();
            this.isAdmin = isAdmin;

            // find the room id:
            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetRoomsRequest());
            GetRoomsResponse gerRoomsRes = JsonResponseDeserializer.DeserializeGetRoomsResponse(data);  // error?

            List<RoomData> rooms = gerRoomsRes.rooms;
            string roomId = "";

            roomId = rooms[rooms.Count - 1].id;

            handleRoom(roomId, roomName, maxPlayers, numOfQuestions, timePerQuestion);
        }

        private void handleRoom(string roomId, string roomName = "", int maxPlayers = 0, int numOfQuestions = 0, int timePerQuestion = 0)
        {
            GetPlayersInRoomRequest req = new GetPlayersInRoomRequest
            {
                roomId = roomId // Change in version 3
            };

            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetPlayersRequest(req));

            GetPlayersInRoomResponse getPlayesrRes = JsonResponseDeserializer.DeserializeGetPlayersInRoomResponse(data);

            LoadRoomData(roomName, maxPlayers, numOfQuestions, timePerQuestion, getPlayesrRes.players);
        }

        private void LoadRoomData(string roomName, int maxPlayers, int numOfQuestions, int timePerQuestion, List<string> players)
        {
            int i = 0;
            RoomTitle.Content = $"You are connected to room {roomName}";
            RoomDetails.Content = $"Max players: {maxPlayers}, Questions: {numOfQuestions}, Time per question: {timePerQuestion}";

            PlayersList.ItemsSource = players;

            if (isAdmin)
            {
                AdminButtons.Visibility = Visibility.Visible;
                LeaveRoomButton.Visibility = Visibility.Collapsed;
            }
            else
            {
                AdminButtons.Visibility = Visibility.Collapsed;
                LeaveRoomButton.Visibility = Visibility.Visible;
            }
        }

        private void btnStartGame_Click(object sender, RoutedEventArgs e)
        {
            
        }

        private void LeaveRoomButton_Click(object sender, RoutedEventArgs e)
        {
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }

        private void btnCloseRoom_Click(object sender, RoutedEventArgs e)
        {
            roomClosed = true; // handle
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }
    }
}
