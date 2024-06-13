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
    /// Interaction logic for CreateRoom.xaml
    /// </summary>
    public partial class CreateRoom : Window
    {
        public CreateRoom()
        {
            InitializeComponent();
        }

        private void btnBack_Click(object sender, RoutedEventArgs e)
        {
            MainWindow mainWindow = new MainWindow();
            mainWindow.Show();
            this.Close();
        }

        private void btnCreateRoom_Click(object sender, RoutedEventArgs e)
        {
            if (RoomNameTextBox.Text == "" || NumberOfPlayersTextBox.Text == "" || NumberOfQuestionsTextBox.Text == "" || TimeForQuestionTextBox.Text == "")
                errorMsg.Content = "Please fill all fields";
            else if(!(Int32.TryParse(NumberOfPlayersTextBox.Text, out int j) && Int32.TryParse(NumberOfQuestionsTextBox.Text, out int i) && Int32.TryParse(TimeForQuestionTextBox.Text, out int l)))
                errorMsg.Content = "Wrong details";
            else
            {
                CreateRoomRequest req = new CreateRoomRequest
                {
                    roomName = RoomNameTextBox.Text,
                    maxUsers = Int32.Parse(NumberOfPlayersTextBox.Text),
                    questionCount = Int32.Parse(NumberOfQuestionsTextBox.Text),
                    answerTimeout = Int32.Parse(TimeForQuestionTextBox.Text)
                };

                string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeCreateRoomRequest(req));
                int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

                if (code == (int)Responses.ERROR)
                    errorMsg.Content = "The room couldn't be created, please try again";
                else
                {
                    Room room = new Room(req.roomName, req.maxUsers, req.questionCount, req.answerTimeout);
                    room.Show();
                    this.Close();
                }
            }
        }
    }
}
