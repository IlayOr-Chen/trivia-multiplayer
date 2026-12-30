using System;
using System.Windows;
using System.Windows.Threading;

namespace TriviaClient
{
    /// <summary>
    /// 1v1 Head-to-Head matchmaking lobby window (v4.0.1 bonus).
    ///
    /// Waits for a second player, displays a 5-second countdown alert once matched,
    /// and launches both players simultaneously into the trivia match.
    /// </summary>
    public partial class HeadToHead : Window
    {
        private readonly string _loggedUsername;
        private readonly bool _isAdmin;
        private readonly DispatcherTimer _pollTimer;
        private readonly DispatcherTimer _countdownTimer;

        private int _countdownRemaining = ProtocolConstants.HeadToHeadCountdownSeconds;
        private int _questionCount = 5;
        private int _answerTimeout = 15;
        private bool _matchFound;

        public HeadToHead(string loggedUsername, bool isAdmin)
        {
            InitializeComponent();
            _loggedUsername = loggedUsername;
            _isAdmin = isAdmin;
            ShowLoggedUser.Text = $"Player: {loggedUsername}";

            _pollTimer = new DispatcherTimer
            {
                Interval = TimeSpan.FromMilliseconds(ProtocolConstants.HeadToHeadPollIntervalMs)
            };
            _pollTimer.Tick += (_, _) => PollMatchState();

            _countdownTimer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1) };
            _countdownTimer.Tick += CountdownTimer_Tick;

            Closed += (_, _) =>
            {
                _pollTimer.Stop();
                _countdownTimer.Stop();
            };

            PollMatchState();
            _pollTimer.Start();
        }

        private void PollMatchState()
        {
            try
            {
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.GetRoomState);

                if (packet.Code == ResponseCode.LeaveRoom)
                {
                    _pollTimer.Stop();
                    _countdownTimer.Stop();
                    MessageBox.Show("Opponent cancelled matchmaking.", "Head-to-Head", MessageBoxButton.OK, MessageBoxImage.Information);
                    Application.Current.MainWindow?.Show();
                    Close();
                    return;
                }

                if (packet.Code != ResponseCode.GetRoomState)
                {
                    return;
                }

                GetRoomStateResponse state = JsonResponseDeserializer.Deserialize<GetRoomStateResponse>(packet.Payload);
                _questionCount = state.questionCount;
                _answerTimeout = state.answerTimeout;

                // Non-admin transitions as soon as the admin starts the match after the 5-second countdown.
                if (state.hasGameBegun)
                {
                    _pollTimer.Stop();
                    _countdownTimer.Stop();
                    LaunchGame();
                    return;
                }

                if (!_matchFound && state.players.Count >= 2)
                {
                    _matchFound = true;
                    string playersSummary = string.Join(" vs ", state.players);
                    StatusTitleText.Text = "Opponent Found!";
                    OpponentInfoText.Text = $"{playersSummary} — Match starts in:";
                    CountdownText.Text = _countdownRemaining.ToString();
                    CountdownText.Visibility = Visibility.Visible;
                    BtnCancel.IsEnabled = false;
                    _countdownTimer.Start();
                }
            }
            catch (Exception ex)
            {
                _pollTimer.Stop();
                _countdownTimer.Stop();
                OpponentInfoText.Text = $"Matchmaking error: {ex.Message}";
            }
        }

        private void CountdownTimer_Tick(object? sender, EventArgs e)
        {
            _countdownRemaining--;
            if (_countdownRemaining > 0)
            {
                CountdownText.Text = _countdownRemaining.ToString();
                return;
            }

            _countdownTimer.Stop();
            CountdownText.Text = "GO!";

            if (_isAdmin)
            {
                try
                {
                    _pollTimer.Stop();
                    ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.StartGame);
                    if (packet.Code != ResponseCode.Error)
                    {
                        LaunchGame();
                    }
                }
                catch (Exception ex)
                {
                    OpponentInfoText.Text = $"Failed to launch match: {ex.Message}";
                }
            }
        }

        private void BtnCancel_Click(object sender, RoutedEventArgs e)
        {
            _pollTimer.Stop();
            _countdownTimer.Stop();

            try
            {
                NetworkClient.Instance.SendAndReceive(_isAdmin ? RequestCode.CloseRoom : RequestCode.LeaveRoom);
            }
            catch
            {
                // Ignore transient errors while cancelling.
            }

            Application.Current.MainWindow?.Show();
            Close();
        }

        private void LaunchGame()
        {
            var gameWindow = new Game(_loggedUsername, _questionCount, _answerTimeout);
            gameWindow.Show();
            Close();
        }
    }
}
