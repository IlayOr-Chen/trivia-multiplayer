using System;
using System.Windows;
using System.Windows.Media;

namespace TriviaClient
{
    /// <summary>
    /// Window allowing authenticated users to contribute custom trivia questions to the server database (v4.0.1 bonus).
    /// </summary>
    public partial class AddQuestion : Window
    {
        public AddQuestion(string loggedUsername)
        {
            InitializeComponent();
            ShowLoggedUser.Text = $"Player: {loggedUsername}";
        }

        private void BtnSubmit_Click(object sender, RoutedEventArgs e)
        {
            string question = QuestionTextBox.Text.Trim();
            string correct = CorrectAnswerTextBox.Text.Trim();
            string wrong1 = WrongAnswer1TextBox.Text.Trim();
            string wrong2 = WrongAnswer2TextBox.Text.Trim();
            string wrong3 = WrongAnswer3TextBox.Text.Trim();

            if (string.IsNullOrEmpty(question) || string.IsNullOrEmpty(correct) ||
                string.IsNullOrEmpty(wrong1) || string.IsNullOrEmpty(wrong2) || string.IsNullOrEmpty(wrong3))
            {
                FeedbackText.Foreground = new SolidColorBrush(Color.FromRgb(248, 113, 113));
                FeedbackText.Text = "Please fill in the question and all 4 answers.";
                return;
            }

            try
            {
                var req = new AddQuestionRequest
                {
                    question = question,
                    correctAnswer = correct,
                    wrongAnswer1 = wrong1,
                    wrongAnswer2 = wrong2,
                    wrongAnswer3 = wrong3
                };

                ServerPacket packet = NetworkClient.Instance.SendAndReceive(
                    RequestCode.AddQuestion,
                    JsonRequestSerializer.Serialize(req));

                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    FeedbackText.Foreground = new SolidColorBrush(Color.FromRgb(248, 113, 113));
                    FeedbackText.Text = err.message;
                    return;
                }

                FeedbackText.Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153));
                FeedbackText.Text = "Question saved successfully! It can now appear in trivia matches.";
                QuestionTextBox.Clear();
                CorrectAnswerTextBox.Clear();
                WrongAnswer1TextBox.Clear();
                WrongAnswer2TextBox.Clear();
                WrongAnswer3TextBox.Clear();
            }
            catch (Exception ex)
            {
                FeedbackText.Foreground = new SolidColorBrush(Color.FromRgb(248, 113, 113));
                FeedbackText.Text = $"Failed to add question: {ex.Message}";
            }
        }

        private void BtnBack_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }
    }
}
