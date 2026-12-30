using System;
using System.Collections.ObjectModel;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Threading;

namespace TriviaClient
{
    /// <summary>
    /// Window listing open multiplayer rooms with automatic 3-second polling refresh (v3.0.0).
    /// </summary>
    public partial class JoinRoom : Window
    {
        private readonly string _loggedUsername;
        private readonly ObservableCollection<RoomData> _rooms = new ObservableCollection<RoomData>();
        private readonly DispatcherTimer _refreshTimer;

        /// <summary>
        /// Initializes the JoinRoom browser and starts the 3-second automatic room-list refresh timer.
        /// </summary>
        /// <param name="loggedUsername">Currently logged-in player's username.</param>
        public JoinRoom(string loggedUsername)
        {
            InitializeComponent();
            _loggedUsername = loggedUsername;
            ShowLoggedUser.Text = $"Player: {loggedUsername}";
            RoomsListBox.ItemsSource = _rooms;

            _refreshTimer = new DispatcherTimer
            {
                Interval = TimeSpan.FromMilliseconds(ProtocolConstants.LobbyRefreshIntervalMs)
            };
            _refreshTimer.Tick += (_, _) => RefreshRooms();

            // Always halt background polling when closing to prevent requests from a closed window.
            Closed += (_, _) => _refreshTimer.Stop();

            RefreshRooms();
            _refreshTimer.Start();
        }

        /// <summary>
        /// Queries GET_ROOMS from the server and updates the ObservableCollection while preserving selection.
        /// </summary>
        private void RefreshRooms()
        {
            try
            {
                int? previouslySelectedId = (RoomsListBox.SelectedItem as RoomData)?.id;

                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.GetRooms);
                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    ErrorMsgText.Text = err.message;
                    return;
                }

                GetRoomsResponse res = JsonResponseDeserializer.Deserialize<GetRoomsResponse>(packet.Payload);
                _rooms.Clear();
                foreach (RoomData room in res.rooms)
                {
                    _rooms.Add(room);
                }

                EmptyStateText.Visibility = _rooms.Count == 0 ? Visibility.Visible : Visibility.Collapsed;

                // Re-select the user's highlighted room if it is still available after refresh.
                if (previouslySelectedId.HasValue)
                {
                    foreach (RoomData room in _rooms)
                    {
                        if (room.id == previouslySelectedId.Value)
                        {
                            RoomsListBox.SelectedItem = room;
                            break;
                        }
                    }
                }
            }
            catch (Exception ex)
            {
                _refreshTimer.Stop();
                ErrorMsgText.Text = $"Failed to refresh rooms: {ex.Message}";
            }
        }

        /// <summary>
        /// Sends a JOIN_ROOM request for the selected room and opens the Room lobby as a member.
        /// </summary>
        /// <param name="sender">Join Selected Room button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnJoinRoom_Click(object sender, RoutedEventArgs e)
        {
            if (RoomsListBox.SelectedItem is not RoomData selectedRoom)
            {
                return;
            }

            try
            {
                _refreshTimer.Stop();
                var req = new JoinRoomRequest { roomId = selectedRoom.id };
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(
                    RequestCode.JoinRoom,
                    JsonRequestSerializer.Serialize(req));

                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    ErrorMsgText.Text = err.message;
                    _refreshTimer.Start();
                    return;
                }

                var roomWindow = new Room(_loggedUsername, isAdmin: false);
                roomWindow.Show();
                Close();
            }
            catch (Exception ex)
            {
                ErrorMsgText.Text = $"Could not join room: {ex.Message}";
            }
        }

        /// <summary>Triggers an immediate manual room-list refresh.</summary>
        /// <param name="sender">Refresh button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnRefresh_Click(object sender, RoutedEventArgs e)
        {
            RefreshRooms();
        }

        /// <summary>Enables the Join button only when a valid room is selected.</summary>
        /// <param name="sender">Rooms ListBox source.</param>
        /// <param name="e">Selection changed arguments.</param>
        private void RoomsListBox_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            BtnJoinRoom.IsEnabled = RoomsListBox.SelectedItem != null;
        }

        /// <summary>Stops auto-refresh and returns to the main menu.</summary>
        /// <param name="sender">Back button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnBack_Click(object sender, RoutedEventArgs e)
        {
            _refreshTimer.Stop();
            Application.Current.MainWindow?.Show();
            Close();
        }
    }
}
