using System;
using System.Windows;

namespace TriviaClient
{
    /// <summary>
    /// Registration window supporting extended user profile fields validated via server regex rules (v1.0.4).
    /// </summary>
    public partial class SignUp : Window
    {
        /// <summary>Initializes the registration window components.</summary>
        public SignUp()
        {
            InitializeComponent();
        }

        /// <summary>
        /// Validates non-empty required inputs, sends a SIGNUP request, and displays server feedback.
        /// </summary>
        /// <param name="sender">Register button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnSignUp_Click(object sender, RoutedEventArgs e)
        {
            string username = UsernameTextBox.Text.Trim();
            string password = PasswordInputBox.Password;
            string email = EmailTextBox.Text.Trim();
            string address = AddressTextBox.Text.Trim();
            string phone = PhoneTextBox.Text.Trim();
            string birthDate = BirthDateTextBox.Text.Trim();

            if (string.IsNullOrEmpty(username) || string.IsNullOrEmpty(password) || string.IsNullOrEmpty(email))
            {
                ErrorMsgText.Text = "Username, password, and email are required.";
                return;
            }

            try
            {
                var req = new SignUpRequest
                {
                    username = username,
                    password = password,
                    email = email,
                    address = address,
                    phone = phone,
                    birthDate = birthDate
                };

                ServerPacket packet = NetworkClient.Instance.SendAndReceive(
                    RequestCode.SignUp,
                    JsonRequestSerializer.Serialize(req));

                if (packet.Code == ResponseCode.Error)
                {
                    ErrorResponse err = JsonResponseDeserializer.Deserialize<ErrorResponse>(packet.Payload);
                    ErrorMsgText.Text = err.message;
                    return;
                }

                MessageBox.Show("Account created successfully. You can now sign in.", "Registration Complete", MessageBoxButton.OK, MessageBoxImage.Information);
                ReturnToMainWindow();
            }
            catch (Exception ex)
            {
                ErrorMsgText.Text = $"Registration failed: {ex.Message}";
            }
        }

        /// <summary>Returns to the login screen without registering.</summary>
        /// <param name="sender">Back button source.</param>
        /// <param name="e">Routed click arguments.</param>
        private void BtnBack_Click(object sender, RoutedEventArgs e)
        {
            ReturnToMainWindow();
        }

        /// <summary>Shows MainWindow and closes this SignUp dialog.</summary>
        private void ReturnToMainWindow()
        {
            Application.Current.MainWindow?.Show();
            Close();
        }
    }
}
