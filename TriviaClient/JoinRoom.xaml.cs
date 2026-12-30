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

            Closed += (_, _) => _refreshTimer.Stop();

            RefreshRooms();
            _refreshTimer.Start();
        }

        /// <summary>
        /// Queries the server for open rooms while preserving the user's current room selection if still present.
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

        private void BtnRefresh_Click(object sender, RoutedEventArgs e)
        {
            RefreshRooms();
        }

        private void RoomsListBox_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            BtnJoinRoom.IsEnabled = RoomsListBox.SelectedItem != null;
        }

        private void BtnBack_Click(object sender, RoutedEventArgs e)
        {
            _refreshTimer.Stop();
            Application.Current.MainWindow?.Show();
            Close();
        }
    }
}
