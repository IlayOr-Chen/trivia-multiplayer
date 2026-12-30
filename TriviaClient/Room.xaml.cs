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

        /// <summary>
        /// Initializes the Room lobby window and begins 3-second GET_ROOM_STATE polling.
        /// </summary>
        /// <param name="loggedUsername">Currently logged-in player's username.</param>
        /// <param name="isAdmin">True if the player created the room; false if joined as a member.</param>
        public Room(string loggedUsername, bool isAdmin)
        {
            InitializeComponent();
            _loggedUsername = loggedUsername;
            _isAdmin = isAdmin;
            ShowLoggedUser.Text = $"Player: {loggedUsername}";

            // Display Start/Close controls only to the room host; members see Leave Room.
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

        /// <summary>
        /// Polls GET_ROOM_STATE to refresh connected players and detect admin room close or match start.
        /// </summary>
        private void PollRoomState()
        {
            try
            {
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.GetRoomState);

                // Server responds with LEAVE_ROOM if the administrator deleted the lobby.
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

                    // Transition members automatically into the live Game window once the host starts.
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

        /// <summary>
        /// Sends START_GAME (admin only) and launches the interactive Game window.
        /// </summary>
        /// <param name="sender">Start Game button source.</param>
        /// <param name="e">Routed click arguments.</param>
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

        /// <summary>
        /// Sends CLOSE_ROOM (admin only), deletes the room, and returns to the main menu.
        /// </summary>
        /// <param name="sender">Close Room button source.</param>
        /// <param name="e">Routed click arguments.</param>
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

        /// <summary>
        /// Sends LEAVE_ROOM (member only) and returns the player to the main menu.
        /// </summary>
        /// <param name="sender">Leave Room button source.</param>
        /// <param name="e">Routed click arguments.</param>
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

        /// <summary>Returns to MainWindow after acknowledging an admin-initiated room closure.</summary>
        /// <param name="sender">Back to Menu button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnReturnMenu_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }

        /// <summary>Opens the Game window with the room's question count and timeout settings.</summary>
        private void LaunchGameWindow()
        {
            var gameWindow = new Game(_loggedUsername, _questionCount, _answerTimeout);
            gameWindow.Show();
            Close();
        }
    }
}
