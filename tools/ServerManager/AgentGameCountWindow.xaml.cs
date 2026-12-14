using System.Windows;
using System.Windows.Input;
using System.Windows.Media;

namespace VSRO_188.ServerManager;
public partial class AgentGameCountWindow : Window
{
    private readonly Func<int,Task<bool>> apply;
    private bool applying;
    public AgentGameCountWindow(int current,Func<int,Task<bool>> execute)
    {
        apply=execute;InitializeComponent();CountText.Text=current.ToString();DetectedCountText.Text=$"Agent {current} · GameServer {current}";
        StatusText.Text="Apply updates certification, MachineManager and map ownership. The cluster must be stopped.";
        StatusText.Visibility=Visibility.Visible;StatusText.Foreground=(Brush)Application.Current.Resources["MutedBrush"];
        Closing+=(_,e)=>{if(applying)e.Cancel=true;};
    }
    private async void Execute_Click(object sender,RoutedEventArgs e)
    {
        if(!int.TryParse(CountText.Text.Trim(),out int count)||count<1||count>8){StatusText.Text="Enter a number from 1 to 8.";StatusText.Foreground=(Brush)Application.Current.Resources["RedBrush"];return;}
        applying=true;ExecuteButton.IsEnabled=CountText.IsEnabled=false;SqlStatusText.Text="Applying…";StatusText.Text="Updating the VSRO188 certification topology…";
        bool applied=false;
        try{if(await apply(count)){SqlStatusText.Text="SQL OK";applied=true;}else{SqlStatusText.Text="Not applied";StatusText.Text="The count was not applied. See the operation log for details.";}}
        catch(Exception error){SqlStatusText.Text="SQL Error";StatusText.Text=error.Message;}
        finally{applying=false;ExecuteButton.IsEnabled=CountText.IsEnabled=true;if(applied)DialogResult=true;}
    }
    private void Header_MouseLeftButtonDown(object sender,MouseButtonEventArgs e){if(e.LeftButton==MouseButtonState.Pressed)DragMove();}
    private void Cancel_Click(object sender,RoutedEventArgs e){if(!applying){DialogResult=false;Close();}}
    private void Close_Click(object sender,RoutedEventArgs e)=>Cancel_Click(sender,e);
}
