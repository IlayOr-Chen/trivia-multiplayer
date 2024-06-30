using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;

namespace TriviaClient
{
    /// <summary>
    /// Interaction logic for SignUp.xaml
    /// </summary>
    public partial class SignUp : Window
    {
        public SignUp()
        {
            InitializeComponent();
        }

        private void btnSignUp_Click(object sender, RoutedEventArgs e)
        {
            if (UsernameTextBox.Text == "" || PasswordBox.Text == "" || EmailTextBox.Text == "")
                errorMsg.Content = "Please fill all fields";
            else
            {
                SignUpRequest req = new SignUpRequest
                {
                    username = UsernameTextBox.Text,
                    password = PasswordBox.Text,
                    email = EmailTextBox.Text
                };

                string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeSignupRequest(req));
                int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

                if (code == (int)Responses.ERROR)
                {
                    errorMsg.Content = "Username is already exists";
                }
                else
                {
                    btnBack_Click(sender, e);
                }
            }
        }

        private void btnBack_Click(object sender, RoutedEventArgs e)
        {
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }
    }
}
