using System;
using System.Globalization;
using System.Windows;

namespace TriviaClient
{
    /// <summary>
    /// Window displaying cumulative career statistics for the currently authenticated user.
    /// </summary>
    public partial class Statistics : Window
    {
        /// <summary>
        /// Initializes the Statistics window and loads the user's career metrics from the server.
        /// </summary>
        /// <param name="loggedUsername">Authenticated player's username.</param>
        public Statistics(string loggedUsername)
        {
            InitializeComponent();
            ShowLoggedUser.Text = $"Player: {loggedUsername}";
            LoadStatistics();
        }

        /// <summary>
        /// Requests GET_PERSONAL_STATS and formats games played, accuracy, answer breakdown, and score.
        /// </summary>
        private void LoadStatistics()
        {
            try
            {
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.GetPersonalStats);
                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    MessageBox.Show(err.message, "Statistics Error", MessageBoxButton.OK, MessageBoxImage.Error);
                    return;
                }

                GetPersonalStatsResponse res = JsonResponseDeserializer.Deserialize<GetPersonalStatsResponse>(packet.Payload);
                // Expected server order: [0] avgTime, [1] correct, [2] total, [3] gamesPlayed, [4] totalScore.
                if (res.statistics.Count >= 4)
                {
                    double.TryParse(res.statistics[0], NumberStyles.Float, CultureInfo.InvariantCulture, out double avgTime);
                    int.TryParse(res.statistics[1], out int correctAnswers);
                    int.TryParse(res.statistics[2], out int totalAnswers);
                    int.TryParse(res.statistics[3], out int gamesPlayed);
                    int totalScore = res.statistics.Count >= 5 && int.TryParse(res.statistics[4], out int parsedScore)
                        ? parsedScore
                        : 0;

                    int wrongAnswers = Math.Max(0, totalAnswers - correctAnswers);
                    double accuracy = totalAnswers > 0 ? (100.0 * correctAnswers / totalAnswers) : 0.0;

                    GamesNumText.Text = $"Games Played: {gamesPlayed}";
                    TotalAnswersText.Text = $"Total Answers: {totalAnswers} ({accuracy:F1}% accuracy)";
                    RightAnswersText.Text = $"Correct Answers: {correctAnswers}";
                    WrongAnswersText.Text = $"Wrong Answers: {wrongAnswers}";
                    AvgTimeText.Text = $"Average Answer Time: {avgTime:F2}s";
                    TotalScoreText.Text = $"Cumulative Score: {totalScore}";
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Could not load statistics: {ex.Message}", "Error", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        /// <summary>Returns to the main menu window.</summary>
        /// <param name="sender">Back button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnBack_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }
    }
}
