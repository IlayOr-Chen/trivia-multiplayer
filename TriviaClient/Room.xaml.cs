using System;
using System.Windows;
using System.Windows.Threading;

namespace TriviaClient
{
    /// <summary>
    /// Waiting lobby window supporting live 3-second polling for player updates,
    /// room closure notifications, and synchronized match startup.
    /// </summary>
    public partial class Room : Window
    {
        private readonly string _loggedUsername;
        private readonly bool _isAdmin;
        private readonly DispatcherTimer _pollTimer;
        private int _questionCount = 5;
        private int _answerTimeout = 15;

        public Room(string loggedUsername, bool isAdmin)
        {
            InitializeComponent();
            _loggedUsername = loggedUsername;
            _isAdmin = isAdmin;
            ShowLoggedUser.Text = $"Player: {loggedUsername}";

            AdminButtonsPanel.Visibility = isAdmin ? Visibility.Visible : Visibility.Collapsed;
            BtnLeaveRoom.Visibility = isAdmin ? Visibility.Collapsed : Visibility.Visible;

            _pollTimer = new DispatcherTimer
            {
                Interval = TimeSpan.FromMilliseconds(ProtocolConstants.LobbyRefreshIntervalMs)
            };
            _pollTimer.Tick += (_, _) => PollRoomState();
            Closed += (_, _) => _pollTimer.Stop();

            PollRoomState();
            _pollTimer.Start();
        }

        private void PollRoomState()
        {
            try
            {
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.GetRoomState);

                if (packet.Code == ResponseCode.LeaveRoom)
                {
                    _pollTimer.Stop();
                    StatusMessageText.Text = "The room administrator closed the room.";
                    AdminButtonsPanel.Visibility = Visibility.Collapsed;
                    BtnLeaveRoom.Visibility = Visibility.Collapsed;
                    BtnReturnMenu.Visibility = Visibility.Visible;
                    return;
                }

                if (packet.Code == ResponseCode.GetRoomState)
                {
                    GetRoomStateResponse state = JsonResponseDeserializer.Deserialize<GetRoomStateResponse>(packet.Payload);
                    _questionCount = state.questionCount;
                    _answerTimeout = state.answerTimeout;

                    RoomTitleText.Text = $"Room: {state.roomName}";
                    RoomDetailsText.Text = $"Max Players: {state.maxPlayers}   |   Questions: {state.questionCount}   |   Time per Question: {state.answerTimeout}s";
                    PlayersListBox.ItemsSource = state.players;

                    if (state.hasGameBegun)
                    {
                        _pollTimer.Stop();
                        LaunchGameWindow();
                    }
                }
            }
            catch (Exception ex)
            {
                _pollTimer.Stop();
                StatusMessageText.Text = $"Lobby sync error: {ex.Message}";
            }
        }

        private void BtnStartGame_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                _pollTimer.Stop();
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.StartGame);

                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    StatusMessageText.Text = err.message;
                    _pollTimer.Start();
                    return;
                }

                LaunchGameWindow();
            }
            catch (Exception ex)
            {
                StatusMessageText.Text = $"Failed to start game: {ex.Message}";
            }
        }

        private void BtnCloseRoom_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                _pollTimer.Stop();
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.CloseRoom);
                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    StatusMessageText.Text = err.message;
                    return;
                }

                Application.Current.MainWindow?.Show();
                Close();
            }
            catch (Exception ex)
            {
                StatusMessageText.Text = $"Failed to close room: {ex.Message}";
            }
        }

        private void BtnLeaveRoom_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                _pollTimer.Stop();
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.LeaveRoom);
                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    StatusMessageText.Text = err.message;
                    _pollTimer.Start();
                    return;
                }

                Application.Current.MainWindow?.Show();
                Close();
            }
            catch (Exception ex)
            {
                StatusMessageText.Text = $"Failed to leave room: {ex.Message}";
            }
        }

        private void BtnReturnMenu_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }

        private void LaunchGameWindow()
        {
            var gameWindow = new Game(_loggedUsername, _questionCount, _answerTimeout);
            gameWindow.Show();
            Close();
        }
    }
}
