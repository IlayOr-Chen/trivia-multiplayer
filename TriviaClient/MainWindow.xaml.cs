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

        /// <summary>
        /// Initializes the main window and establishes an encrypted TCP session with the server.
        /// </summary>
        public MainWindow()
        {
            InitializeComponent();
            Closed += MainWindow_Closed;
            ConnectToServer();
        }

        /// <summary>
        /// Connects to the Trivia server on startup, runs the RSA/AES handshake, and updates the status bar.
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
        /// Updates the footer badge showing the active transport encryption mode.
        /// </summary>
        /// <param name="description">Human-readable protocol/security status text.</param>
        public void SetProtocolStatus(string description)
        {
            EncryptionBadgeText.Text = description;
        }

        /// <summary>
        /// Sends a LOGIN request with entered credentials and switches to the main menu on success.
        /// </summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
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

        /// <summary>
        /// Sends a LOGOUT request and restores the unauthenticated login view.
        /// </summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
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

        /// <summary>Opens the SignUp window and hides MainWindow until registration finishes.</summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnSignUp_Click(object sender, RoutedEventArgs e)
        {
            var signUpWindow = new SignUp();
            signUpWindow.Show();
            Hide();
        }

        /// <summary>Opens the CreateRoom configuration window.</summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnCreateRoom_Click(object sender, RoutedEventArgs e)
        {
            var createRoomWindow = new CreateRoom(_loggedUsername);
            createRoomWindow.Show();
            Hide();
        }

        /// <summary>Opens the JoinRoom browsing window.</summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnJoinRoom_Click(object sender, RoutedEventArgs e)
        {
            var joinRoomWindow = new JoinRoom(_loggedUsername);
            joinRoomWindow.Show();
            Hide();
        }

        /// <summary>Enters 1v1 Head-to-Head matchmaking and opens the HeadToHead lobby window.</summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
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

        /// <summary>Opens the AddQuestion window to submit a custom trivia question to the server.</summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnAddQuestion_Click(object sender, RoutedEventArgs e)
        {
            var addQuestionWindow = new AddQuestion(_loggedUsername);
            addQuestionWindow.Show();
            Hide();
        }

        /// <summary>Opens the personal Statistics window for the logged-in user.</summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnStats_Click(object sender, RoutedEventArgs e)
        {
            var statsWindow = new Statistics(_loggedUsername);
            statsWindow.Show();
            Hide();
        }

        /// <summary>Opens the Top 5 global HighScores leaderboard window.</summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnHighScores_Click(object sender, RoutedEventArgs e)
        {
            var highScoresWindow = new HighScores(_loggedUsername);
            highScoresWindow.Show();
            Hide();
        }

        /// <summary>Closes the application cleanly.</summary>
        /// <param name="sender">Event source button.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnQuit_Click(object sender, RoutedEventArgs e)
        {
            Close();
        }

        /// <summary>Disconnects the TCP socket and shuts down the WPF application when MainWindow closes.</summary>
        /// <param name="sender">Event source window.</param>
        /// <param name="e">Event arguments.</param>
        private void MainWindow_Closed(object? sender, EventArgs e)
        {
            NetworkClient.Instance.Disconnect();
            Application.Current.Shutdown();
        }

        /// <summary>Toggles visibility between the login form and the authenticated main menu.</summary>
        /// <param name="authenticated">True to show the main menu; false to show the login form.</param>
        private void SetAuthenticatedUi(bool authenticated)
        {
            LoginPanel.Visibility = authenticated ? Visibility.Collapsed : Visibility.Visible;
            MenuPanel.Visibility = authenticated ? Visibility.Visible : Visibility.Collapsed;
            BtnSignOut.Visibility = authenticated ? Visibility.Visible : Visibility.Collapsed;
            LoggedUserBadge.Text = authenticated ? $"Player: {_loggedUsername}" : string.Empty;
            WelcomeBannerText.Text = authenticated ? $"Welcome, {_loggedUsername}" : "Welcome";
        }

        /// <summary>Moves keyboard focus to the password box when Enter is pressed in the username field.</summary>
        /// <param name="sender">Username TextBox.</param>
        /// <param name="e">Key event arguments.</param>
        private void UsernameTextBox_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Enter)
            {
                PasswordInputBox.Focus();
            }
        }

        /// <summary>Submits the login form when Enter is pressed in the password box.</summary>
        /// <param name="sender">PasswordBox control.</param>
        /// <param name="e">Key event arguments.</param>
        private void PasswordInputBox_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Enter)
            {
                BtnLogin_Click(sender, e);
            }
        }
    }
}
