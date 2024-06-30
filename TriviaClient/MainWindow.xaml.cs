using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Security.Permissions;
using System.Text;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Navigation;
using System.Windows.Shapes;

namespace TriviaClient
{
    /// <summary>
    /// Interaction logic for MainWindow.xaml
    /// </summary>
    enum Responses
    {
        ERROR = 250,
        LOGIN = 201,
        SIGNUP = 151,
        LOGOUT = 11,
        GET_ROOMS = 21,
        GET_PLAYERS_IN_ROOM = 31,
        GET_HIGH_SCORE = 41,
        GET_PERSONAL_STATS = 51,
        JOIN_ROOM = 61,
        CREATE_ROOM = 71,
        CLOSE_ROOM = 81,
        START_GAME = 91,
        GET_ROOM_STATE = 101,
        LEAVE_ROOM = 111
    }

    public class Communicator : BackgroundWorker
    {
        public NetworkStream clientStream { get; set; }
        public TcpClient client {  get; set; }
    }
    public partial class MainWindow : Window
    {
        private string loggedUsername = "";
        private Communicator background_worker = new Communicator();
        private const string IP = "127.0.0.1";
        private const int PORT = 5732;
        private bool isConnected = true;

        public MainWindow()
        {
            InitializeComponent();

            background_worker.WorkerSupportsCancellation = true;
            background_worker.WorkerReportsProgress = true;

            background_worker.DoWork += background_worker_DoWork;
            background_worker.RunWorkerAsync();
        }

        private void background_worker_DoWork(object sender, DoWorkEventArgs e)
        {
            try
            {
                TcpClient client = new TcpClient();
                IPEndPoint serverEndPoint = new IPEndPoint(IPAddress.Parse(IP), PORT);
                client.Connect(serverEndPoint); 
                NetworkStream clientStream = client.GetStream();

                background_worker.clientStream = clientStream;
                background_worker.client = client;

                while (isConnected) {}

                clientStream.Close();
                client.Close();
            }
            catch (Exception ex)
            {
                MessageBox.Show("No Connection With The Server");
                Application.Current.Dispatcher.InvokeAsync(() => { Close(); });
            }
        }

        public string sendAndRecieve(string req)
        {
            try
            {
                byte[] buffer = new ASCIIEncoding().GetBytes(req);
                background_worker.clientStream.Write(buffer, 0, buffer.Length);
                background_worker.clientStream.Flush();
                buffer = new byte[4096];
                int bytesRead = background_worker.clientStream.Read(buffer, 0, 4096);

                if(bytesRead == 0)
                {
                    MessageBox.Show("There was an error with the connection with the server");
                }

                string receivedData = System.Text.Encoding.UTF8.GetString(buffer, 0, bytesRead);

                return receivedData;
            }
            catch (Exception ex)
            {
                MessageBox.Show("Error communicating with server: " + ex.Message);
                return "";
            }
        }
        public string ReceiveResponse()
        {
            try
            {
                byte[] buffer = new byte[4096];

                background_worker.clientStream.ReadTimeout = 200;

                int bytesRead = background_worker.clientStream.Read(buffer, 0, 4096);

                if (bytesRead == 0)
                {
                    return "";
                }

                return System.Text.Encoding.UTF8.GetString(buffer, 0, bytesRead);
            }
            catch (IOException)
            {
                // Timeout occurred while waiting for server response
                return "";
            }
            catch (Exception ex)
            {
                MessageBox.Show("Error receiving a message from server: " + ex.Message);
                return "";
            }
        }
        public void SendRequest(string req)
        {
            try
            {
                byte[] buffer = new ASCIIEncoding().GetBytes(req);
                background_worker.clientStream.Write(buffer, 0, buffer.Length);
                background_worker.clientStream.Flush();
            }
            catch (Exception ex)
            {
                MessageBox.Show("Error sending a message to server: " + ex.Message);
            }
        }

        private void btnLogin_Click(object sender, RoutedEventArgs e)
        {
            if (UsernameTextBox.Text == "" || PasswordBox.Text == "")
                errorMsg.Content = "Please fill all fields";
            else
            {
                LoginRequest loginRequest = new LoginRequest
                {
                    username = UsernameTextBox.Text,
                    password = PasswordBox.Text
                };

                string data = sendAndRecieve(JsonRequestSerializer.SerializeLoginRequest(loginRequest));
                int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

                if(code == (int)Responses.ERROR)
                    errorMsg.Content = "Wrong details";
                else
                {
                    loggedUsername = UsernameTextBox.Text;
                    errorMsg.Content = "";

                    loginStackPanel.Visibility = Visibility.Hidden;
                    showLoggedUser.Content = loggedUsername;
                    helloLoggedUser.Content = "Hello " + loggedUsername;
                    btnJoinRoom.IsEnabled = true;
                    btnCreateRoom.IsEnabled = true;
                    btnStats.IsEnabled = true;
                    btnHighScores.IsEnabled = true;
                    btnSignUp.Visibility = Visibility.Collapsed;
                    btnSignOut.Visibility = Visibility.Visible;
                }
            }
        }
        private void btnQuit_Click(object sender, RoutedEventArgs e)
        {
            isConnected = false;
            Close();
        }

        private void btnSignUp_Click(object sender, RoutedEventArgs e)
        {
            SignUp signUpWindow = new SignUp();
            signUpWindow.Show();
            this.Hide();
        }

        private void btnCreateRoom_Click(object sender, RoutedEventArgs e)
        {
            CreateRoom createRoomWindow = new CreateRoom(loggedUsername);
            createRoomWindow.Show();
            this.Hide();
        }

        private void btnJoinRoom_Click(object sender, RoutedEventArgs e)
        {
            JoinRoom joinRoomWindow = new JoinRoom(loggedUsername);
            joinRoomWindow.Show();
            this.Hide();
        }

        private void btnStats_Click(object sender, RoutedEventArgs e)
        {
            Statistics statsWindow = new Statistics(loggedUsername);
            statsWindow.Show();
            this.Hide();
        }

        private void btnHighScores_Click(object sender, RoutedEventArgs e)
        {
            HighScores highScoresWindow = new HighScores(loggedUsername);
            highScoresWindow.Show();
            this.Hide();
        }

        private void btnSignOut_Click(object sender, RoutedEventArgs e)
        {
            string data = sendAndRecieve(JsonRequestSerializer.SerializeLogoutRequest());
            int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

            if (code == (int)Responses.ERROR)
                MessageBox.Show("There was an error, please try again.");
            else
            {
                loggedUsername = "";

                loginStackPanel.Visibility = Visibility.Visible;
                showLoggedUser.Content = "";
                helloLoggedUser.Content = "";
                btnJoinRoom.IsEnabled = false;
                btnCreateRoom.IsEnabled = false;
                btnStats.IsEnabled = false;
                btnHighScores.IsEnabled = false;
                btnSignUp.Visibility = Visibility.Visible;
                btnSignOut.Visibility = Visibility.Collapsed;
            }
        }
        private void UsernameTextBox_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Enter)
            {
                PasswordBox.Focus();
            }
        }

        private void PasswordBox_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Enter)
            {
                btnLogin_Click(sender, e);
            }
        }
    }
}
