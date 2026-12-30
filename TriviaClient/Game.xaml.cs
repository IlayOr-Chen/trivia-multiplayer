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

        private void UpdateHud()
        {
            int remaining = Math.Max(0, _totalQuestions - _questionsAnswered);
            RemainingQuestionsText.Text = $"Remaining: {remaining}";
            CorrectCountText.Text = $"Correct: {_correctAnswers}";
            TimerText.Text = $"{_secondsRemaining}s";
        }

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

        private async void AnswerButton_Click(object sender, RoutedEventArgs e)
        {
            if (_isSubmitting || sender is not Button btn || !int.TryParse(btn.Tag?.ToString(), out int answerId))
            {
                return;
            }

            await SubmitSelectedAnswerAsync(answerId);
        }

        private async Task SubmitSelectedAnswerAsync(int answerId)
        {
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

        private void BtnBackToMenu_Click(object sender, RoutedEventArgs e)
        {
            Application.Current.MainWindow?.Show();
            Close();
        }

        private void SetAnswerButtonsEnabled(bool enabled)
        {
            foreach (Button btn in _answerButtons)
            {
                btn.IsEnabled = enabled;
            }
        }

        private void ResetAnswerButtonStyles()
        {
            Brush defaultBrush = (Brush)FindResource("PrimaryAccentBrush");
            foreach (Button btn in _answerButtons)
            {
                btn.Background = defaultBrush;
            }
        }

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
