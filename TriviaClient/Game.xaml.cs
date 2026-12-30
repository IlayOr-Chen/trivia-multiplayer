using System;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Threading;

namespace TriviaClient
{
    /// <summary>
    /// Interactive multiplayer trivia match window supporting live per-question timers,
    /// answer feedback, peer completion waiting, and ranked match results (v4.0.0).
    /// </summary>
    public partial class Game : Window
    {
        private readonly string _loggedUsername;
        private readonly int _totalQuestions;
        private readonly int _answerTimeout;
        private readonly DispatcherTimer _questionTimer;
        private readonly DispatcherTimer _resultsPollTimer;
        private readonly Button[] _answerButtons;

        private int _questionsAnswered;
        private int _correctAnswers;
        private int _secondsRemaining;
        private bool _isSubmitting;
        private bool _gameEndedOnServer;

        /// <summary>
        /// Initializes the live trivia Game window, timers, and loads the first question from the server.
        /// </summary>
        /// <param name="loggedUsername">Currently logged-in player's username.</param>
        /// <param name="totalQuestions">Total number of questions configured for the match.</param>
        /// <param name="answerTimeout">Per-question countdown limit in seconds.</param>
        public Game(string loggedUsername, int totalQuestions, int answerTimeout)
        {
            InitializeComponent();
            _loggedUsername = loggedUsername;
            _totalQuestions = Math.Max(1, totalQuestions);
            _answerTimeout = Math.Max(5, answerTimeout);
            _answerButtons = new[] { BtnAnswer1, BtnAnswer2, BtnAnswer3, BtnAnswer4 };

            PlayerNameText.Text = $"Player: {loggedUsername}";
            UpdateHud();

            _questionTimer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1) };
            _questionTimer.Tick += QuestionTimer_Tick;

            _resultsPollTimer = new DispatcherTimer
            {
                Interval = TimeSpan.FromMilliseconds(ProtocolConstants.ResultsPollIntervalMs)
            };
            _resultsPollTimer.Tick += (_, _) => PollGameResults();

            Closed += (_, _) =>
            {
                _questionTimer.Stop();
                _resultsPollTimer.Stop();
            };

            LoadNextQuestion();
        }

        /// <summary>Refreshes the top HUD counters (remaining questions, correct score, timer).</summary>
        private void UpdateHud()
        {
            int remaining = Math.Max(0, _totalQuestions - _questionsAnswered);
            RemainingQuestionsText.Text = $"Remaining: {remaining}";
            CorrectCountText.Text = $"Correct: {_correctAnswers}";
            TimerText.Text = $"{_secondsRemaining}s";
        }

        /// <summary>
        /// Requests GET_QUESTION from the server, populates the 4 answer buttons, and starts the timer.
        /// Transitions to the waiting-for-results view when no questions remain.
        /// </summary>
        private void LoadNextQuestion()
        {
            try
            {
                _questionTimer.Stop();
                ResetAnswerButtonStyles();
                FeedbackText.Text = string.Empty;

                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.GetQuestion);
                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    StatusFooterText.Text = err.message;
                    EnterWaitingForResults();
                    return;
                }

                GetQuestionResponse res = JsonResponseDeserializer.Deserialize<GetQuestionResponse>(packet.Payload);
                // Status 0 indicates the player has completed every question in the match.
                if (res.status != ProtocolConstants.StatusOk || res.answers.Count == 0)
                {
                    EnterWaitingForResults();
                    return;
                }

                QuestionText.Text = res.question;
                for (int i = 0; i < _answerButtons.Length; i++)
                {
                    string key = (i + 1).ToString();
                    if (res.answers.TryGetValue(key, out string? answerText))
                    {
                        _answerButtons[i].Content = new TextBlock
                        {
                            Text = answerText,
                            TextWrapping = TextWrapping.Wrap,
                            TextAlignment = TextAlignment.Center
                        };
                        _answerButtons[i].Visibility = Visibility.Visible;
                        _answerButtons[i].IsEnabled = true;
                    }
                    else
                    {
                        _answerButtons[i].Visibility = Visibility.Collapsed;
                    }
                }

                _secondsRemaining = _answerTimeout;
                _isSubmitting = false;
                UpdateHud();
                _questionTimer.Start();
            }
            catch (Exception ex)
            {
                _questionTimer.Stop();
                StatusFooterText.Text = $"Error loading question: {ex.Message}";
            }
        }

        /// <summary>
        /// Decrements the per-question timer once per second and submits a timeout answer (ID 0) at zero.
        /// </summary>
        /// <param name="sender">Question DispatcherTimer.</param>
        /// <param name="e">Tick event arguments.</param>
        private async void QuestionTimer_Tick(object? sender, EventArgs e)
        {
            _secondsRemaining--;
            TimerText.Text = $"{Math.Max(0, _secondsRemaining)}s";

            if (_secondsRemaining <= 0)
            {
                _questionTimer.Stop();
                await SubmitSelectedAnswerAsync(ProtocolConstants.TimeoutAnswerId);
            }
        }

        /// <summary>
        /// Handles user click on one of the 4 answer buttons and submits the chosen answer ID.
        /// </summary>
        /// <param name="sender">Clicked answer Button whose Tag holds the answer ID ("1".."4").</param>
        /// <param name="e">Routed click arguments.</param>
        private async void AnswerButton_Click(object sender, RoutedEventArgs e)
        {
            if (_isSubmitting || sender is not Button btn || !int.TryParse(btn.Tag?.ToString(), out int answerId))
            {
                return;
            }

            await SubmitSelectedAnswerAsync(answerId);
        }

        /// <summary>
        /// Submits <paramref name="answerId"/> to the server, highlights correct/wrong answers briefly, and loads next question.
        /// </summary>
        /// <param name="answerId">Chosen answer ID (1..4) or ProtocolConstants.TimeoutAnswerId (0) on timeout.</param>
        /// <returns>Asynchronous task completing after brief visual feedback and loading the next question.</returns>
        private async Task SubmitSelectedAnswerAsync(int answerId)
        {
            // Guard against double-clicks or timer ticks racing with a manual selection.
            if (_isSubmitting)
            {
                return;
            }

            _isSubmitting = true;
            _questionTimer.Stop();
            SetAnswerButtonsEnabled(false);

            try
            {
                var req = new SubmitAnswerRequest { answerId = answerId };
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(
                    RequestCode.SubmitAnswer,
                    JsonRequestSerializer.Serialize(req));

                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    FeedbackText.Text = err.message;
                    return;
                }

                SubmitAnswerResponse res = JsonResponseDeserializer.Deserialize<SubmitAnswerResponse>(packet.Payload);
                _questionsAnswered++;

                bool isCorrect = answerId != ProtocolConstants.TimeoutAnswerId && answerId == res.correctAnswerId;
                if (isCorrect)
                {
                    _correctAnswers++;
                    FeedbackText.Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153));
                    FeedbackText.Text = "Correct!";
                }
                else
                {
                    FeedbackText.Foreground = new SolidColorBrush(Color.FromRgb(248, 113, 113));
                    FeedbackText.Text = answerId == ProtocolConstants.TimeoutAnswerId
                        ? "Time expired!"
                        : "Incorrect answer.";
                }

                HighlightAnswers(answerId, res.correctAnswerId);
                UpdateHud();

                await Task.Delay(ProtocolConstants.AnswerFeedbackDelayMs);
                LoadNextQuestion();
            }
            catch (Exception ex)
            {
                StatusFooterText.Text = $"Answer submission failed: {ex.Message}";
            }
        }

        /// <summary>Switches the view to the waiting panel and begins polling GET_GAME_RESULTS.</summary>
        private void EnterWaitingForResults()
        {
            _questionTimer.Stop();
            QuestionPanel.Visibility = Visibility.Collapsed;
            WaitingPanel.Visibility = Visibility.Visible;
            TimerBadge.Visibility = Visibility.Collapsed;

            PollGameResults();
            if (!_gameEndedOnServer)
            {
                _resultsPollTimer.Start();
            }
        }

        /// <summary>
        /// Polls GET_GAME_RESULTS until all players finish, then displays the ranked Results leaderboard.
        /// </summary>
        private void PollGameResults()
        {
            try
            {
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.GetGameResults);
                if (packet.Code != ResponseCode.GetGameResults)
                {
                    return;
                }

                GetGameResultsResponse res = JsonResponseDeserializer.Deserialize<GetGameResultsResponse>(packet.Payload);
                if (res.status != ProtocolConstants.StatusOk)
                {
                    return;
                }

                _resultsPollTimer.Stop();
                _gameEndedOnServer = true;

                WaitingPanel.Visibility = Visibility.Collapsed;
                BtnLeaveGame.Visibility = Visibility.Collapsed;
                ResultsPanel.Visibility = Visibility.Visible;

                ResultsListBox.ItemsSource = res.results;
                WinnerBannerText.Text = res.results.Count > 0
                    ? $"Winner: {res.results[0].username} ({res.results[0].score} pts)"
                    : "Match Complete";
            }
            catch (Exception ex)
            {
                _resultsPollTimer.Stop();
                StatusFooterText.Text = $"Error polling results: {ex.Message}";
            }
        }

        /// <summary>
        /// Sends LEAVE_GAME if the match is still active on the server and returns to MainWindow.
        /// </summary>
        /// <param name="sender">Leave Game button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnLeaveGame_Click(object sender, RoutedEventArgs e)
        {
            _questionTimer.Stop();
            _resultsPollTimer.Stop();

            if (!_gameEndedOnServer)
            {
                try
                {
                    NetworkClient.Instance.SendAndReceive(RequestCode.LeaveGame);
                }
                catch
                {
                    // Ignore transient errors while exiting.
                }
            }

            Application.Current.MainWindow?.Show();
            Close();
        }

        /// <summary>Returns to MainWindow from the completed Match Results screen.</summary>
        /// <param name="sender">Return to Main Menu button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnBackToMenu_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }

        /// <summary>Enables or disables all 4 answer buttons simultaneously.</summary>
        /// <param name="enabled">True to allow clicks; false to lock during feedback delay.</param>
        private void SetAnswerButtonsEnabled(bool enabled)
        {
            foreach (Button btn in _answerButtons)
            {
                btn.IsEnabled = enabled;
            }
        }

        /// <summary>Resets all 4 answer buttons back to the default accent background brush.</summary>
        private void ResetAnswerButtonStyles()
        {
            Brush defaultBrush = (Brush)FindResource("PrimaryAccentBrush");
            foreach (Button btn in _answerButtons)
            {
                btn.Background = defaultBrush;
            }
        }

        /// <summary>Highlights the correct answer button in green and any wrong selection in red.</summary>
        /// <param name="selectedId">Answer ID selected by the user (0 if timed out).</param>
        /// <param name="correctId">Server-reported correct answer ID (1..4).</param>
        private void HighlightAnswers(int selectedId, int correctId)
        {
            Brush successBrush = (Brush)FindResource("SuccessBrush");
            Brush dangerBrush = (Brush)FindResource("DangerBrush");

            if (correctId >= 1 && correctId <= _answerButtons.Length)
            {
                _answerButtons[correctId - 1].Background = successBrush;
            }

            if (selectedId >= 1 && selectedId <= _answerButtons.Length && selectedId != correctId)
            {
                _answerButtons[selectedId - 1].Background = dangerBrush;
            }
        }
    }
}
