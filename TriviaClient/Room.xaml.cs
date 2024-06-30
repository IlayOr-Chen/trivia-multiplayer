using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading;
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
        private bool update = true;
        private Thread listeningT;
        private Thread updatePlayersT;
        private Object thisLock = new Object();
        private readonly object lockObj = new object();

        public Room(string loggedUsername, bool isAdmin)
        {
            InitializeComponent();
            showLoggedUser.Content = loggedUsername;
            this.isAdmin = isAdmin;

            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetRoomStateRequest());
            GetRoomStateResponse roomState = JsonResponseDeserializer.DeserializeGetRoomStateResponse(data);

            LoadRoomData(roomState.roomName, roomState.maxPlayers, roomState.questionCount, roomState.answerTimeout);

            updatePlayersT = new Thread(UpdatePlayersListBox);
            updatePlayersT.Start();
        }

        private void LoadRoomData(string roomName, int maxPlayers, int numOfQuestions, int timePerQuestion)
        {
            RoomTitle.Content = $"You are connected to room {roomName}";
            RoomDetails.Content = $"max_number_players: {maxPlayers}, number_of_questions: {numOfQuestions}, time_per_question: {timePerQuestion}";

            if (isAdmin)
            {
                AdminButtons.Visibility = Visibility.Visible;
                btnLeaveRoom.Visibility = Visibility.Collapsed;
                btnOK.Visibility = Visibility.Collapsed;
            }
            else
            {
                AdminButtons.Visibility = Visibility.Collapsed;
                btnLeaveRoom.Visibility = Visibility.Visible;
                btnOK.Visibility = Visibility.Collapsed;
            }
        }

        private void UpdatePlayersListBox()
        {
            while (!roomClosed)
            {
                try
                {
                    string data = "";

                    lock (thisLock)
                    {
                        Dispatcher.Invoke(() =>
                        {
                            data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetRoomStateRequest());
                        });
                    }

                    if (data != "")
                    {
                        int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

                        if (code == (int)Responses.GET_ROOM_STATE)
                        {
                            GetRoomStateResponse roomState = JsonResponseDeserializer.DeserializeGetRoomStateResponse(data);

                            Dispatcher.Invoke(() =>
                            {
                                PlayersListBox.ItemsSource = roomState.players;
                            });
                        }
                        else if (code == (int)Responses.LEAVE_ROOM)
                        {
                            // receive the GetRoomState response from the server:
                            lock (thisLock)
                            {
                                Dispatcher.Invoke(() =>
                                {
                                   (Application.Current.MainWindow as MainWindow).ReceiveResponse();
                                });
                            }

                            roomClosed = true;

                            Dispatcher.Invoke(() =>
                            {
                                errorMsg.Content = "The admin closed the room, press OK to continue.";
                                btnLeaveRoom.Visibility = Visibility.Collapsed;
                                AdminButtons.Visibility = Visibility.Collapsed;
                                btnOK.Visibility = Visibility.Visible;
                            });
                        }
                    }

                    Thread.Sleep(3000);
                }
                catch (Exception ex)
                {
                    Dispatcher.Invoke(() =>
                    {
                        MessageBox.Show("Error updating player list box: " + ex.Message);
                    });
                    break;
                }
            }
        }

        private void btnStartGame_Click(object sender, RoutedEventArgs e)
        {
            
        }

        private void btnCloseRoom_Click(object sender, RoutedEventArgs e)
        {
            roomClosed = true;
            Thread.Sleep(100);

            string data = "";

            lock (thisLock)
            {
                Dispatcher.Invoke(() =>
                {
                    data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeCloseRoomRequest());
                });
            }

            if (data != "")
            {
                int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

                if (code == (int)Responses.CLOSE_ROOM)
                {
                    (Application.Current.MainWindow as MainWindow).Show();
                    this.Close();
                }
            }

        }

        private void btnLeaveRoom_Click(object sender, RoutedEventArgs e)
        {
            string data = "";

            lock (thisLock)
            {
                data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeLeaveRoomRequest());
            }

            if (data != "")
            {
                int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

                if (code == (int)Responses.ERROR)
                {
                    errorMsg.Content = "Leave room failed, try again.";
                }
                else if (code == (int)Responses.LEAVE_ROOM)
                {
                    (Application.Current.MainWindow as MainWindow).Show();
                    this.Close();
                }
            }
        }

        private void btnOK_Click(object sender, RoutedEventArgs e)
        {
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }
    }
}
