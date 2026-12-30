using System;
using System.Windows;

namespace TriviaClient
{
    /// <summary>
    /// Window for configuring and launching a new multiplayer trivia room.
    /// </summary>
    public partial class CreateRoom : Window
    {
        private readonly string _loggedUsername;

        /// <summary>
        /// Initializes the CreateRoom window for the authenticated user.
        /// </summary>
        /// <param name="loggedUsername">Currently logged-in player's username.</param>
        public CreateRoom(string loggedUsername)
        {
            InitializeComponent();
            _loggedUsername = loggedUsername;
            ShowLoggedUser.Text = $"Player: {loggedUsername}";
        }

        /// <summary>
        /// Parses room settings, sends a CREATE_ROOM request, and opens the Room lobby as admin on success.
        /// </summary>
        /// <param name="sender">Create Room button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnCreateRoom_Click(object sender, RoutedEventArgs e)
        {
            string roomName = RoomNameTextBox.Text.Trim();
            if (string.IsNullOrEmpty(roomName) ||
                !int.TryParse(NumberOfPlayersTextBox.Text.Trim(), out int maxUsers) ||
                !int.TryParse(NumberOfQuestionsTextBox.Text.Trim(), out int questionCount) ||
                !int.TryParse(TimeForQuestionTextBox.Text.Trim(), out int answerTimeout))
            {
                ErrorMsgText.Text = "Please enter a valid room name and numeric settings.";
                return;
            }

            try
            {
                var req = new CreateRoomRequest
                {
                    roomName = roomName,
                    maxUsers = maxUsers,
                    questionCount = questionCount,
                    answerTimeout = answerTimeout
                };

                ServerPacket packet = NetworkClient.Instance.SendAndReceive(
                    RequestCode.CreateRoom,
                    JsonRequestSerializer.Serialize(req));

                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    ErrorMsgText.Text = err.message;
                    return;
                }

                // Transition immediately into the waiting Room lobby with administrator privileges.
                var roomWindow = new Room(_loggedUsername, isAdmin: true);
                roomWindow.Show();
                Close();
            }
            catch (Exception ex)
            {
                ErrorMsgText.Text = $"Failed to create room: {ex.Message}";
            }
        }

        /// <summary>Returns to the main menu without creating a room.</summary>
        /// <param name="sender">Back button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnBack_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }
    }
}
