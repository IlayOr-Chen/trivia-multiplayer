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
        public Statistics(string loggedUsername)
        {
            InitializeComponent();
            ShowLoggedUser.Text = $"Player: {loggedUsername}";
            LoadStatistics();
        }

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

        private void BtnBack_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }
    }
}
