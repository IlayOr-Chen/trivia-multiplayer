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
        /// <summary>
        /// Initializes the HighScores window and queries the server for global rankings.
        /// </summary>
        /// <param name="loggedUsername">Authenticated player's username.</param>
        public HighScores(string loggedUsername)
        {
            InitializeComponent();
            ShowLoggedUser.Text = $"Player: {loggedUsername}";
            LoadHighScores();
        }

        /// <summary>
        /// Requests GET_HIGH_SCORE and renders ranked username/score pairs into the leaderboard ListBox.
        /// </summary>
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

                // Server encodes leaderboard entries as alternating pairs: [username, score, ...].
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
