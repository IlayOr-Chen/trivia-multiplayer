using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Linq;
using System.Net.Sockets;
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
    /// Interaction logic for JoinRoom.xaml
    /// </summary>
    public partial class CurrRoom
    {
        public int roomId { get; set; }
        public string name { get; set; }
        public CurrRoom(int roomId, string name)
        {
            this.roomId = roomId;
            this.name = name;
        }
    }
    public partial class JoinRoom : Window
    {
        public ObservableCollection<CurrRoom> Rooms { get; set; }
        private string loggedUsername;
        public JoinRoom(string loggedUsername)
        {
            int i = 0;

            InitializeComponent();
            showLoggedUser.Content = loggedUsername;
            this.loggedUsername = loggedUsername;

            Rooms = new ObservableCollection<CurrRoom>();
            RoomsListBox.ItemsSource = Rooms;

            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetRoomsRequest());
            GetRoomsResponse getRoomsRes = JsonResponseDeserializer.DeserializeGetRoomsResponse(data);

            if (getRoomsRes != null && getRoomsRes.rooms != null)
            {
                // print all the rooms names
                for (i = 0; i < getRoomsRes.rooms.Count; i++)
                {
                    Rooms.Add(new CurrRoom(getRoomsRes.rooms[i].id, getRoomsRes.rooms[i].name));
                }
            }
        }

        private void btnJoinRoom_Click(object sender, RoutedEventArgs e)
        {
            CurrRoom selectedRoom = RoomsListBox.SelectedItem as CurrRoom;

            if (selectedRoom != null)
            {
                JoinRoomRequest req = new JoinRoomRequest
                {
                    roomId = selectedRoom.roomId
                };

                string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeJoinRoomRequest(req));
                int code = JsonResponseDeserializer.bitsToInt(data.Substring(0, 8));

                if (code == (int)Responses.ERROR)
                {
                    errorMsg.Content = "You can't join to room " + selectedRoom.name;
                }
                else
                {
                    Room room = new Room(selectedRoom.roomId, loggedUsername);
                    room.Show();
                    this.Close();
                }
            }
        }

        private void btnRefresh_Click(object sender, RoutedEventArgs e)
        {
            JoinRoom room = new JoinRoom(loggedUsername);
            room.Show();
            this.Close();
        }

        private void RoomsListBox_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (RoomsListBox.SelectedItem != null)
            {
                btnJoinRoom.IsEnabled = true; 
            }
            else
            {
                btnJoinRoom.IsEnabled = false; 
            }
        }
        private void btnBack_Click(object sender, RoutedEventArgs e)
        {
            (Application.Current.MainWindow as MainWindow).Show();
            this.Close();
        }
    }
}