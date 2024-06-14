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
        public string roomId { get; set; }
        public string name { get; set; }
        public CurrRoom(string roomId, string name)
        {
            this.roomId = roomId;
            this.name = name;
        }
    }
    public partial class JoinRoom : Window
    {
        public ObservableCollection<CurrRoom> Rooms { get; set; }
        public JoinRoom()
        {
            int i = 0;

            InitializeComponent();

            Rooms = new ObservableCollection<CurrRoom>();
            RoomsListBox.ItemsSource = Rooms;

            string data = (Application.Current.MainWindow as MainWindow).sendAndRecieve(JsonRequestSerializer.SerializeGetRoomsRequest());
            GetRoomsResponse getRoomsRes = JsonResponseDeserializer.DeserializeGetRoomsResponse(data);

            // print all the rooms names
            for (i = 0; i < getRoomsRes.rooms.Count; i++)
            {
                Rooms.Add(new CurrRoom(getRoomsRes.rooms[i].id, getRoomsRes.rooms[i].name));
            }
        }

        private void btnJoinRoom_Click(object sender, RoutedEventArgs e)
        {
            CurrRoom selectedRoom = RoomsListBox.SelectedItem as CurrRoom;

            if (selectedRoom != null)
            {
                Room room = new Room(selectedRoom.roomId);
                room.Show();
                this.Close();
            }
        }

        private void btnRefresh_Click(object sender, RoutedEventArgs e)
        {
            JoinRoom room = new JoinRoom();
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