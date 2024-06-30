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
    /// Interaction logic for HighScores.xaml
    /// </summary>
    public partial class HighScores : Window
    {
        public HighScores(string loggedUsername)
        {
            InitializeComponent();
            showLoggedUser.Content = loggedUsername;

            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetHighScoreRequest());

            GetHighScoreResponse res = JsonResponseDeserializer.DeserializeGetHighScoreResponse(data);

            if (res.statistics.Count == 6)
            {
                username1.Content = res.statistics[0] + " - " + res.statistics[1];
                username2.Content = res.statistics[2] + " - " + res.statistics[3];
                username3.Content = res.statistics[4] + " - " + res.statistics[5];
            }
        }
        private void btnBack_Click(object sender, RoutedEventArgs e)
        {
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }
    }
}
