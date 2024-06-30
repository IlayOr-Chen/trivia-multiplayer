using System;
using System.Collections.Generic;
using System.Linq;
using System.Reflection;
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
    /// Interaction logic for Statistics.xaml
    /// </summary>
    public partial class Statistics : Window
    {
        public Statistics(string loggedUsername)
        {
            InitializeComponent();
            showLoggedUser.Content = loggedUsername;

            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetPersonalStatsRequest());

            GetPersonalStatsResponse res = JsonResponseDeserializer.DeserializeGetPersonalStatsResponse(data);

            if (res != null && res.statistics != null && res.statistics.Count == 4)
            {
                gamesNum.Content = "Number of games - " + res.statistics[3];
                rightAnswersNum.Content = "Number of total answers - " + res.statistics[2];
                wrongAnswersNum.Content = "Number of right answers - " + res.statistics[1];
                avgTimeForQuestion.Content = "Average time for answer - " + double.Parse(res.statistics[0]).ToString("F2");
            }
            else
            {
                MessageBox.Show("Error occurred");
            }
        }
        private void btnBack_Click(object sender, RoutedEventArgs e)
        {
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }
    }
}
