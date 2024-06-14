using System;
using System.Windows;
using System.Windows.Controls;

namespace TriviaClient
{
    /// <summary>
    /// Interaction logic for CreateRoom.xaml
    /// </summary>
    public partial class CreateRoom : Window
    {
        private string loggedUsername;
        public CreateRoom(string loggedUsername)
        {
            InitializeComponent();
            showLoggedUser.Content = loggedUsername;
            this.loggedUsername = loggedUsername;
        }

        private void btnBack_Click(object sender, RoutedEventArgs e)
        {
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }

        private void btnCreateRoom_Click(object sender, RoutedEventArgs e)
        {
            if (string.IsNullOrEmpty(RoomNameTextBox.Text) ||
                string.IsNullOrEmpty(NumberOfPlayersTextBox.Text) ||
                string.IsNullOrEmpty(NumberOfQuestionsTextBox.Text) ||
                string.IsNullOrEmpty(TimeForQuestionTextBox.Text))
            {
                errorMsg.Content = "Please fill all fields";
            }
            else if (!int.TryParse(NumberOfPlayersTextBox.Text, out int maxUsers) ||
                     !int.TryParse(NumberOfQuestionsTextBox.Text, out int questionCount) ||
                     !int.TryParse(TimeForQuestionTextBox.Text, out int answerTimeout))
            {
                errorMsg.Content = "Invalid details";
            }
            else
            {
                CreateRoomRequest req = new CreateRoomRequest
                {
                    roomName = RoomNameTextBox.Text,
                    maxUsers = maxUsers,
                    questionCount = questionCount,
                    answerTimeout = answerTimeout
                };

                string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeCreateRoomRequest(req));
                int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

                if (code == (int)Responses.ERROR)
                {
                    errorMsg.Content = "The room couldn't be created, please try again";
                }
                else
                {
                    Room room = new Room(req.roomName, req.maxUsers, req.questionCount, req.answerTimeout, true, loggedUsername);
                    room.Show();
                    this.Close();
                }
            }
        }
    }
}
