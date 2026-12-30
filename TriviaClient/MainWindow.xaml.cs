using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Input;

namespace TriviaClient
{
    /// <summary>
    /// Primary application window hosting server connection/hosting, authentication, and the main multiplayer menu.
    /// </summary>
    public partial class MainWindow : Window
    {
        private string _loggedUsername = string.Empty;
        private Process? _hostedServerProcess;

        /// <summary>
        /// Initializes MainWindow, shows the local LAN IPv4 hint, and attempts a quick localhost auto-connect.
        /// </summary>
        public MainWindow()
        {
            InitializeComponent();
            Closed += MainWindow_Closed;
            LocalIpHintText.Text = $"Your LAN IP (for friends to join): {GetLocalLanIp()}";
            TryAutoConnectLocalhost();
        }

        /// <summary>
        /// Attempts a silent connection to localhost:5732 on startup if a server is already running.
        /// If unavailable, leaves the user on the Connect / Host Local Server panel.
        /// </summary>
        private void TryAutoConnectLocalhost()
        {
            try
            {
                NetworkClient.Instance.Connect(ProtocolConstants.DefaultServerIp, ProtocolConstants.DefaultServerPort);
                OnConnected(ProtocolConstants.DefaultServerIp, ProtocolConstants.DefaultServerPort, hostedLocally: false);
            }
            catch
            {
                SetConnectionUi(connected: false);
            }
        }

        /// <summary>
        /// Connects to the user-specified Server IP and Port and performs the RSA-2048/AES-256 handshake.
        /// </summary>
        /// <param name="sender">Connect button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnConnect_Click(object sender, RoutedEventArgs e)
        {
            string host = ServerIpTextBox.Text.Trim();
            if (string.IsNullOrEmpty(host) ||
                !int.TryParse(ServerPortTextBox.Text.Trim(), out int port) ||
                port < 1024 || port > 65535)
            {
                ConnectErrorText.Text = "Please enter a valid Server IP and port (1024-65535).";
                return;
            }

            try
            {
                ConnectErrorText.Text = string.Empty;
                NetworkClient.Instance.Connect(host, port);
                OnConnected(host, port, hostedLocally: false);
            }
            catch (Exception ex)
            {
                ConnectErrorText.Text = $"Could not connect to {host}:{port} — {ex.Message}";
            }
        }

        /// <summary>
        /// Launches TriviaServer.exe (or Trivia.exe) locally in the background and connects automatically.
        /// </summary>
        /// <param name="sender">Host Local Server button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private async void BtnHostLocal_Click(object sender, RoutedEventArgs e)
        {
            string? serverPath = LocateLocalServerExecutable();
            if (serverPath == null)
            {
                ConnectErrorText.Text = "TriviaServer.exe was not found next to TriviaClient.exe. Place both executables in the same folder or start the server manually.";
                return;
            }

            BtnHostLocal.IsEnabled = false;
            BtnConnect.IsEnabled = false;
            ConnectErrorText.Text = string.Empty;
            ConnectionStatusText.Text = "Starting local Trivia server...";

            try
            {
                StartLocalServerProcess(serverPath);

                // Poll localhost:5732 up to 5 seconds until the server finishes RSA keygen and listen().
                bool connected = false;
                Exception? lastError = null;
                DateTime deadline = DateTime.UtcNow.AddSeconds(5);

                while (DateTime.UtcNow < deadline)
                {
                    try
                    {
                        NetworkClient.Instance.Connect(ProtocolConstants.DefaultServerIp, ProtocolConstants.DefaultServerPort);
                        connected = true;
                        break;
                    }
                    catch (Exception ex)
                    {
                        lastError = ex;
                        await Task.Delay(200);
                    }
                }

                if (!connected)
                {
                    StopLocalServerProcess();
                    ConnectErrorText.Text = $"Local server started but failed to accept connections: {lastError?.Message}";
                    ConnectionStatusText.Text = "Not connected";
                    return;
                }

                OnConnected(ProtocolConstants.DefaultServerIp, ProtocolConstants.DefaultServerPort, hostedLocally: true);
            }
            catch (Exception ex)
            {
                StopLocalServerProcess();
                ConnectErrorText.Text = $"Failed to launch local server: {ex.Message}";
                ConnectionStatusText.Text = "Not connected";
            }
            finally
            {
                BtnHostLocal.IsEnabled = true;
                BtnConnect.IsEnabled = true;
            }
        }

        /// <summary>
        /// Disconnects from the current server (stopping any locally hosted server) to allow choosing another host.
        /// </summary>
        /// <param name="sender">Change Server button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnDisconnect_Click(object sender, RoutedEventArgs e)
        {
            NetworkClient.Instance.Disconnect();
            StopLocalServerProcess();
            _loggedUsername = string.Empty;
            PasswordInputBox.Clear();
            SetConnectionUi(connected: false);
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
        /// <param name="sender">Sign In button source.</param>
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
        /// <param name="sender">Sign Out button source.</param>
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
        /// <param name="sender">Create Account button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnSignUp_Click(object sender, RoutedEventArgs e)
        {
            var signUpWindow = new SignUp();
            signUpWindow.Show();
            Hide();
        }

        /// <summary>Opens the CreateRoom configuration window.</summary>
        /// <param name="sender">Create Room button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnCreateRoom_Click(object sender, RoutedEventArgs e)
        {
            var createRoomWindow = new CreateRoom(_loggedUsername);
            createRoomWindow.Show();
            Hide();
        }

        /// <summary>Opens the JoinRoom browsing window.</summary>
        /// <param name="sender">Join Room button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnJoinRoom_Click(object sender, RoutedEventArgs e)
        {
            var joinRoomWindow = new JoinRoom(_loggedUsername);
            joinRoomWindow.Show();
            Hide();
        }

        /// <summary>Enters 1v1 Head-to-Head matchmaking and opens the HeadToHead lobby window.</summary>
        /// <param name="sender">Head-to-Head button source.</param>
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
        /// <param name="sender">Add Question button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnAddQuestion_Click(object sender, RoutedEventArgs e)
        {
            var addQuestionWindow = new AddQuestion(_loggedUsername);
            addQuestionWindow.Show();
            Hide();
        }

        /// <summary>Opens the personal Statistics window for the logged-in user.</summary>
        /// <param name="sender">My Statistics button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnStats_Click(object sender, RoutedEventArgs e)
        {
            var statsWindow = new Statistics(_loggedUsername);
            statsWindow.Show();
            Hide();
        }

        /// <summary>Opens the Top 5 global HighScores leaderboard window.</summary>
        /// <param name="sender">Leaderboard button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnHighScores_Click(object sender, RoutedEventArgs e)
        {
            var highScoresWindow = new HighScores(_loggedUsername);
            highScoresWindow.Show();
            Hide();
        }

        /// <summary>Closes the application cleanly.</summary>
        /// <param name="sender">Quit button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnQuit_Click(object sender, RoutedEventArgs e)
        {
            Close();
        }

        /// <summary>
        /// Disconnects the TCP client, gracefully stops any locally hosted server, and shuts down WPF.
        /// </summary>
        /// <param name="sender">Event source window.</param>
        /// <param name="e">Event arguments.</param>
        private void MainWindow_Closed(object? sender, EventArgs e)
        {
            NetworkClient.Instance.Disconnect();
            StopLocalServerProcess();
            Application.Current.Shutdown();
        }

        /// <summary>Updates header/footer status badges and transitions into the Login view after connecting.</summary>
        /// <param name="host">Connected server IP or hostname.</param>
        /// <param name="port">Connected server port.</param>
        /// <param name="hostedLocally">True if this client spawned the local server process.</param>
        private void OnConnected(string host, int port, bool hostedLocally)
        {
            ConnectionStatusText.Text = hostedLocally
                ? $"Hosting locally on port {port} (LAN IP: {GetLocalLanIp()})"
                : $"Connected to {host}:{port}";
            SetProtocolStatus(NetworkClient.Instance.ActiveSecurityDescription);
            SetConnectionUi(connected: true);
        }

        /// <summary>Switches between the Connect/Host view and the Login view.</summary>
        /// <param name="connected">True when a live encrypted server session is open.</param>
        private void SetConnectionUi(bool connected)
        {
            ConnectPanel.Visibility = connected ? Visibility.Collapsed : Visibility.Visible;
            LoginPanel.Visibility = connected ? Visibility.Visible : Visibility.Collapsed;
            MenuPanel.Visibility = Visibility.Collapsed;
            BtnDisconnect.Visibility = connected ? Visibility.Visible : Visibility.Collapsed;
            BtnSignOut.Visibility = Visibility.Collapsed;
            LoggedUserBadge.Text = string.Empty;

            if (!connected)
            {
                ConnectionStatusText.Text = "Not connected";
                SetProtocolStatus("Security: Waiting for connection...");
            }
        }

        /// <summary>Toggles visibility between the login form and the authenticated main menu.</summary>
        /// <param name="authenticated">True to show the main menu; false to show the login form.</param>
        private void SetAuthenticatedUi(bool authenticated)
        {
            LoginPanel.Visibility = authenticated ? Visibility.Collapsed : Visibility.Visible;
            MenuPanel.Visibility = authenticated ? Visibility.Visible : Visibility.Collapsed;
            BtnSignOut.Visibility = authenticated ? Visibility.Visible : Visibility.Collapsed;
            BtnDisconnect.Visibility = authenticated ? Visibility.Collapsed : Visibility.Visible;
            LoggedUserBadge.Text = authenticated ? $"Player: {_loggedUsername}" : string.Empty;
            WelcomeBannerText.Text = authenticated ? $"Welcome, {_loggedUsername}" : "Welcome";
        }

        /// <summary>
        /// Searches the application directory (and local Visual Studio build paths) for TriviaServer.exe or Trivia.exe.
        /// </summary>
        /// <returns>Full path to the server executable if found; otherwise null.</returns>
        private static string? LocateLocalServerExecutable()
        {
            string baseDir = AppContext.BaseDirectory;
            string[] candidates =
            {
                Path.Combine(baseDir, "TriviaServer.exe"),
                Path.Combine(baseDir, "Trivia.exe"),
                Path.GetFullPath(Path.Combine(baseDir, "..", "..", "..", "..", "Trivia", "x64", "Release", "Trivia.exe")),
                Path.GetFullPath(Path.Combine(baseDir, "..", "..", "..", "..", "Trivia", "x64", "Debug", "Trivia.exe"))
            };

            return candidates.FirstOrDefault(File.Exists);
        }

        /// <summary>
        /// Starts the C++ Trivia server process hidden in the background with redirected stdin for graceful EXIT.
        /// </summary>
        /// <param name="serverPath">Full path to the server executable.</param>
        private void StartLocalServerProcess(string serverPath)
        {
            StopLocalServerProcess();

            var psi = new ProcessStartInfo
            {
                FileName = serverPath,
                WorkingDirectory = Path.GetDirectoryName(serverPath) ?? AppContext.BaseDirectory,
                UseShellExecute = false,
                CreateNoWindow = true,
                RedirectStandardInput = true,
                RedirectStandardOutput = true,
                RedirectStandardError = true
            };

            _hostedServerProcess = Process.Start(psi);
        }

        /// <summary>
        /// Sends the graceful "EXIT" command to any locally hosted server process and waits for exit.
        /// </summary>
        private void StopLocalServerProcess()
        {
            if (_hostedServerProcess == null)
            {
                return;
            }

            try
            {
                if (!_hostedServerProcess.HasExited)
                {
                    _hostedServerProcess.StandardInput.WriteLine("EXIT");
                    _hostedServerProcess.StandardInput.Flush();
                    if (!_hostedServerProcess.WaitForExit(2000))
                    {
                        _hostedServerProcess.Kill();
                        _hostedServerProcess.WaitForExit(2000);
                    }
                }
            }
            catch
            {
                // Ignore cleanup errors if the server already exited.
            }
            finally
            {
                _hostedServerProcess.Dispose();
                _hostedServerProcess = null;
            }
        }

        /// <summary>
        /// Detects the machine's primary non-loopback IPv4 LAN address for multiplayer sharing.
        /// </summary>
        /// <returns>IPv4 string (e.g., "192.168.1.42"), or "127.0.0.1" if offline.</returns>
        private static string GetLocalLanIp()
        {
            try
            {
                foreach (IPAddress ip in Dns.GetHostEntry(Dns.GetHostName()).AddressList)
                {
                    if (ip.AddressFamily == AddressFamily.InterNetwork && !IPAddress.IsLoopback(ip))
                    {
                        return ip.ToString();
                    }
                }
            }
            catch
            {
                // Fallback to loopback when network enumeration fails.
            }

            return ProtocolConstants.DefaultServerIp;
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
