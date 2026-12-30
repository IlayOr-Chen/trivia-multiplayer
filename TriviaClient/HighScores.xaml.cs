using System;
using System.Collections.Generic;
using System.Windows;

namespace TriviaClient
{
    /// <summary>
    /// Window displaying the top 5 global trivia players ordered by cumulative score.
    /// </summary>
    public partial class HighScores : Window
    {
        public HighScores(string loggedUsername)
        {
            InitializeComponent();
            ShowLoggedUser.Text = $"Player: {loggedUsername}";
            LoadHighScores();
        }

        private void LoadHighScores()
        {
            try
            {
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.GetHighScore);
                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    MessageBox.Show(err.message, "Leaderboard Error", MessageBoxButton.OK, MessageBoxImage.Error);
                    return;
                }

                GetHighScoreResponse res = JsonResponseDeserializer.Deserialize<GetHighScoreResponse>(packet.Payload);
                var entries = new List<string>();

                // Server sends alternating pairs: [username, score, username, score, ...]
                for (int i = 0; i + 1 < res.statistics.Count; i += 2)
                {
                    int rank = (i / 2) + 1;
                    string username = res.statistics[i];
                    string score = res.statistics[i + 1];
                    entries.Add($"#{rank}   {username,-18}   {score} pts");
                }

                ScoresListBox.ItemsSource = entries;
                EmptyScoresText.Visibility = entries.Count == 0 ? Visibility.Visible : Visibility.Collapsed;
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Could not load high scores: {ex.Message}", "Error", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private void BtnBack_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }
    }
}
