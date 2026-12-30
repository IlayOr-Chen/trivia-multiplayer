using System;
using System.Windows;
using System.Windows.Input;

namespace TriviaClient
{
    /// <summary>
    /// Primary application window hosting authentication and the main multiplayer menu.
    /// </summary>
    public partial class MainWindow : Window
    {
        private string _loggedUsername = string.Empty;

        public MainWindow()
        {
            InitializeComponent();
            Closed += MainWindow_Closed;
            ConnectToServer();
        }

        /// <summary>
        /// Connects to the Trivia server on startup and updates the status indicator.
        /// </summary>
        private void ConnectToServer()
        {
            try
            {
                NetworkClient.Instance.Connect();
                ConnectionStatusText.Text = $"Connected to {ProtocolConstants.DefaultServerIp}:{ProtocolConstants.DefaultServerPort}";
                SetProtocolStatus(NetworkClient.Instance.ActiveSecurityDescription);
            }
            catch (Exception ex)
            {
                ConnectionStatusText.Text = "Disconnected";
                MessageBox.Show(
                    $"Could not connect to the Trivia server ({ProtocolConstants.DefaultServerIp}:{ProtocolConstants.DefaultServerPort}).\n\n{ex.Message}",
                    "Connection Error",
                    MessageBoxButton.OK,
                    MessageBoxImage.Error);
                Close();
            }
        }

        /// <summary>
        /// Updates the footer badge showing the active transport security mode.
        /// </summary>
        /// <param name="description">Human-readable protocol/encryption label.</param>
        public void SetProtocolStatus(string description)
        {
            EncryptionBadgeText.Text = description;
        }

        private void BtnLogin_Click(object sender, RoutedEventArgs e)
        {
            string username = UsernameTextBox.Text.Trim();
            string password = PasswordInputBox.Password;

            if (string.IsNullOrEmpty(username) || string.IsNullOrEmpty(password))
            {
                ErrorMsgText.Text = "Please enter both username and password.";
                return;
            }

            try
            {
                var req = new LoginRequest { username = username, password = password };
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(
                    RequestCode.Login,
                    JsonRequestSerializer.Serialize(req));

                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    ErrorMsgText.Text = err.message;
                    return;
                }

                _loggedUsername = username;
                ErrorMsgText.Text = string.Empty;
                MenuErrorText.Text = string.Empty;
                SetAuthenticatedUi(true);
            }
            catch (Exception ex)
            {
                ErrorMsgText.Text = $"Communication error: {ex.Message}";
            }
        }

        private void BtnSignOut_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.Logout);
                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    MenuErrorText.Text = err.message;
                    return;
                }

                _loggedUsername = string.Empty;
                PasswordInputBox.Clear();
                SetAuthenticatedUi(false);
            }
            catch (Exception ex)
            {
                MenuErrorText.Text = $"Logout error: {ex.Message}";
            }
        }

        private void BtnSignUp_Click(object sender, RoutedEventArgs e)
        {
            var signUpWindow = new SignUp();
            signUpWindow.Show();
            Hide();
        }

        private void BtnCreateRoom_Click(object sender, RoutedEventArgs e)
        {
            var createRoomWindow = new CreateRoom(_loggedUsername);
            createRoomWindow.Show();
            Hide();
        }

        private void BtnJoinRoom_Click(object sender, RoutedEventArgs e)
        {
            var joinRoomWindow = new JoinRoom(_loggedUsername);
            joinRoomWindow.Show();
            Hide();
        }

        private void BtnHeadToHead_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                ServerPacket packet = NetworkClient.Instance.SendAndReceive(RequestCode.JoinHeadToHead);
                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    MenuErrorText.Text = err.message;
                    return;
                }

                JoinHeadToHeadResponse res = JsonResponseDeserializer.Deserialize<JoinHeadToHeadResponse>(packet.Payload);
                MenuErrorText.Text = string.Empty;

                var h2hWindow = new HeadToHead(_loggedUsername, res.isAdmin);
                h2hWindow.Show();
                Hide();
            }
            catch (Exception ex)
            {
                MenuErrorText.Text = $"Matchmaking error: {ex.Message}";
            }
        }

        private void BtnAddQuestion_Click(object sender, RoutedEventArgs e)
        {
            var addQuestionWindow = new AddQuestion(_loggedUsername);
            addQuestionWindow.Show();
            Hide();
        }

        private void BtnStats_Click(object sender, RoutedEventArgs e)
        {
            var statsWindow = new Statistics(_loggedUsername);
            statsWindow.Show();
            Hide();
        }

        private void BtnHighScores_Click(object sender, RoutedEventArgs e)
        {
            var highScoresWindow = new HighScores(_loggedUsername);
            highScoresWindow.Show();
            Hide();
        }

        private void BtnQuit_Click(object sender, RoutedEventArgs e)
        {
            Close();
        }

        private void MainWindow_Closed(object? sender, EventArgs e)
        {
            NetworkClient.Instance.Disconnect();
            Application.Current.Shutdown();
        }

        private void SetAuthenticatedUi(bool authenticated)
        {
            LoginPanel.Visibility = authenticated ? Visibility.Collapsed : Visibility.Visible;
            MenuPanel.Visibility = authenticated ? Visibility.Visible : Visibility.Collapsed;
            BtnSignOut.Visibility = authenticated ? Visibility.Visible : Visibility.Collapsed;
            LoggedUserBadge.Text = authenticated ? $"Player: {_loggedUsername}" : string.Empty;
            WelcomeBannerText.Text = authenticated ? $"Welcome, {_loggedUsername}" : "Welcome";
        }

        private void UsernameTextBox_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Enter)
            {
                PasswordInputBox.Focus();
            }
        }

        private void PasswordInputBox_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Enter)
            {
                BtnLogin_Click(sender, e);
            }
        }
    }
}
