using System.ComponentModel;
using System.Diagnostics;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;
namespace VSRO_188.ServerManager;
public partial class MainWindow : Window
{
    private readonly ManagerConfig config;
    private readonly DispatcherTimer timer=new(){Interval=TimeSpan.FromSeconds(1.2)};
    public List<ServerItem> Services {get;private set;}=new();
    private bool closing,dbBusy,logVisible=true;
    private Task? refreshTask;
    private readonly ServerLifecycle lifecycle=new();
    private Process? operation;
    private UIElement[] pages=Array.Empty<UIElement>();
    public MainWindow(ManagerConfig settings)
    {
        config=settings;InitializeComponent();pages=new UIElement[]{ServersPage,RegisterAccountPage,BackupDatabasePage,InstallDatabasePage,Db2MediaPage,CleanFullDatabasePage,SetupPage,SettingsPage};
        foreach(var page in new[]{BackupDatabasePage,InstallDatabasePage,CleanFullDatabasePage})page.Configure(config.Database,()=>!lifecycle.IsBusy&&operation==null&&!Services.Any(s=>s.IsRunning),value=>{dbBusy=value;UpdateLifecycleControls();},()=>!lifecycle.IsBusy&&operation==null&&!closing);
        Reload();ApplyTheme();ManagerLog.Added+=OnLog;timer.Tick+=async(_,_)=>await RefreshAsync();
    }
    private void Reload()
    {
        Services=Catalog.Load(config);foreach(var service in Services)service.OperationAllowed=()=>!dbBusy&&!lifecycle.IsBusy&&operation==null&&!closing;
        AuthList.ItemsSource=Services.Where(s=>s.Key=="Certification").ToList();ControlList.ItemsSource=Services.Where(s=>s.Role=="Core"&&s.Key!="Certification").ToList();
        AgentList.ItemsSource=Services.Where(s=>s.Role=="Agent").ToList();GameList.ItemsSource=Services.Where(s=>s.Role=="Game").ToList();SmcList.ItemsSource=Services.Where(s=>s.Role=="SMC").ToList();
    }
    private async void Window_Loaded(object sender,RoutedEventArgs e){await RefreshAsync();if(!App.SmokeTest)timer.Start();ManagerLog.Write("[READY] VSRO188 live server monitor started.");}
    private void Window_Closing(object? sender,CancelEventArgs e)
    {
        if(dbBusy){e.Cancel=true;ManagerLog.Write("Finish or cancel database maintenance before closing.");return;}
        if(operation!=null||lifecycle.IsBusy){e.Cancel=true;lifecycle.CancelStart();ManagerLog.Write("Waiting for the current server operation to finish before closing.");return;}
        closing=true;timer.Stop();ManagerLog.Added-=OnLog;Native.Restore();try{config.Save();}catch(System.IO.IOException){}
    }
    public Task RefreshAsync()=>closing?Task.CompletedTask:refreshTask??=RefreshCoreAsync();
    private async Task RefreshCoreAsync()
    {
        await Task.Yield();
        try{var snapshot=await Task.Run(()=>ProcessMonitor.Sample(Services));if(closing)return;foreach(var service in Services)service.Apply(snapshot.GetValueOrDefault(service.LaunchPath));
            AgentLimitText.Text="  ·  "+Services.Count(s=>s.Role=="Agent"&&s.Enabled)+"/8 enabled";GameLimitText.Text="  ·  "+Services.Count(s=>s.Role=="Game"&&s.Enabled)+"/8 enabled";
            bool error=Services.Any(s=>s.StatusText=="Error");OverallStatusText.Text=(error?"Error":"Ready")+" · "+Services.Count(s=>s.IsRunning)+"/"+Services.Count+" EXE";OverallStatusDot.Fill=(Brush)Application.Current.Resources[error?"RedBrush":"GreenBrush"];CommandManager.InvalidateRequerySuggested();
        }catch(Exception error){ManagerLog.Write("[MONITOR] "+error.Message);OverallStatusText.Text="Monitor error";}finally{refreshTask=null;}
    }
    private void OnLog(string line)=>Dispatcher.BeginInvoke(()=>{if(closing)return;LogBox.AppendText(line+Environment.NewLine);if(LogBox.Text.Length>100000)LogBox.Text=LogBox.Text[^75000..];LogBox.ScrollToEnd();});
    private async Task<bool> RunCluster(string action,int? count=null,CancellationToken token=default)
    {
        if(App.SmokeTest||operation!=null||dbBusy)return false;bool success=false;bool started=false;
        try{var start=new ProcessStartInfo("powershell.exe"){UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=config.RuntimeRoot,RedirectStandardOutput=true,RedirectStandardError=true};
            foreach(string arg in new[]{"-NoProfile","-ExecutionPolicy","Bypass","-File",config.ClusterScript(),"-Action",action,"-RuntimeRoot",config.RuntimeRoot})start.ArgumentList.Add(arg);if(count.HasValue){start.ArgumentList.Add("-Count");start.ArgumentList.Add(count.Value.ToString());}
            operation=new Process{StartInfo=start};operation.OutputDataReceived+=(_,e)=>{if(e.Data!=null)ManagerLog.Write(e.Data);};operation.ErrorDataReceived+=(_,e)=>{if(e.Data!=null)ManagerLog.Write(e.Data);};
            UpdateLifecycleControls();token.ThrowIfCancellationRequested();ManagerLog.Write("[CLUSTER] "+action+" / "+config.RuntimeRoot);operation.Start();started=true;operation.BeginOutputReadLine();operation.BeginErrorReadLine();await operation.WaitForExitAsync(token);operation.WaitForExit();token.ThrowIfCancellationRequested();success=operation.ExitCode==0;ManagerLog.Write("[CLUSTER] "+action+" exit "+operation.ExitCode);
        }catch(OperationCanceledException){if(started&&operation is {HasExited:false}){operation.Kill();await operation.WaitForExitAsync();}throw;}
        catch(Exception error){ManagerLog.Write("[ERROR] "+error.Message);}
        finally{operation?.Dispose();operation=null;UpdateLifecycleControls();await RefreshAsync();}return success;
    }
    private void UpdateLifecycleControls()
    {
        AutoStartButton.IsEnabled=!dbBusy&&!lifecycle.IsBusy&&operation==null;
        AutoStartButton.Content=lifecycle.IsStopping?"Stopping...":lifecycle.IsStarting?"Starting...":operation!=null?"Working...":"▶  Auto Start";
        CloseAllButton.IsEnabled=!dbBusy&&!lifecycle.IsStopping&&(operation==null||lifecycle.IsStarting);
        CommandManager.InvalidateRequerySuggested();
    }
    private async void AutoStart_Click(object sender,RoutedEventArgs e)
    {
        if(dbBusy||operation!=null||lifecycle.IsBusy||App.SmokeTest)return;
        Task task=lifecycle.StartAsync(async token=>{
            try{
                ManagerLog.Write("[AUTO] Certification > Global > Machine > Download > Gateway > Farm > Shard > Agent 1..N > GameServer 1..N > SMC");
                if(!await RunCluster("Start",token:token))return;
                token.ThrowIfCancellationRequested();await RefreshAsync();token.ThrowIfCancellationRequested();
                var smc=Services.Single(s=>s.Key=="SMC");if(!smc.IsRunning)await smc.StartServiceAsync(token);
                token.ThrowIfCancellationRequested();ManagerLog.Write("[READY] Auto Start completed.");
            }catch(OperationCanceledException){ManagerLog.Write("[AUTO] Auto Start canceled. No further services will be launched.");throw;}
        });
        UpdateLifecycleControls();try{await task;}catch(Exception error){ManagerLog.Write("[AUTO ERROR] "+error.Message);}finally{UpdateLifecycleControls();}
    }
    private async void CloseAllExe_Click(object sender,RoutedEventArgs e)
    {
        if(dbBusy||App.SmokeTest||(operation!=null&&!lifecycle.IsStarting&&!lifecycle.IsStopping))return;
        Task task=lifecycle.CloseAllAsync(CloseAllAsync);UpdateLifecycleControls();
        try{await task;}catch(Exception error){ManagerLog.Write("[CLOSE ERROR] "+error.Message);}finally{UpdateLifecycleControls();}
    }
    private async Task CloseAllAsync()
    {
        ManagerLog.Write("[CONTROL] Auto Start stopped. Closing all managed executables...");
        // SMC is the last startup step and the first shutdown step.
        await RefreshAsync();foreach(var item in Services.Where(s=>s.Role=="SMC"&&s.IsRunning)){
            try{await item.StopServiceAsync();}catch(Exception error){ManagerLog.Write("[CLOSE WARN] SMC: "+error.Message);}
        }
        await RunCluster("Stop");
        // A launch already submitted to Windows can become visible after the script exits.
        // Repeat discovery and close in reverse order while every start action is blocked.
        for(int pass=0;pass<2;pass++){
            if(pass>0)await Task.Delay(700);
            await RefreshAsync();
            foreach(var item in ServerStartupOrder.Ordered(Services).Reverse().Where(s=>s.IsRunning)){
                try{await item.StopServiceAsync();}catch(Exception error){ManagerLog.Write("[CLOSE WARN] "+item.DisplayName+": "+error.Message);}
            }
        }
        await RefreshAsync();
        var remaining=await Task.Run(()=>ProcessMonitor.Sample(Services));
        if(remaining.Count>0)throw new InvalidOperationException("Some managed executables are still running. See the shutdown log.");
        ManagerLog.Write("[CONTROL] Close All EXE completed. Auto Start is stopped.");
    }
    private void ShowAll_Click(object sender,RoutedEventArgs e){foreach(var item in Services.Where(s=>s.IsRunning))item.Show();}
    private void HideAll_Click(object sender,RoutedEventArgs e){foreach(var item in Services.Where(s=>s.IsRunning))item.Hide();}
    private void AgentGameCount_Click(object sender,RoutedEventArgs e){if(dbBusy||operation!=null||lifecycle.IsBusy)return;new AgentGameCountWindow(Services.Count(s=>s.Role=="Game"&&s.Enabled),ApplyCountAsync){Owner=this}.ShowDialog();}
    private async Task<bool> ApplyCountAsync(int count){await RefreshAsync();bool running=Services.Any(s=>s.Role!="SMC"&&s.IsRunning);if(running&&!await RunCluster("Stop"))return false;bool result=await RunCluster("SetCount",count);if(result){Native.Restore();Reload();await RefreshAsync();}return result;}
    private void ShowPage(UIElement page){if(dbBusy){ManagerLog.Write("Finish or cancel the database operation first.");return;}foreach(var item in pages)item.Visibility=item==page?Visibility.Visible:Visibility.Collapsed;var buttons=new[]{ServersNavButton,RegisterNavButton,BackupNavButton,InstallNavButton,Db2MediaNavButton,CleanDatabaseNavButton,SetupNavButton,SettingsNavButton};for(int i=0;i<pages.Length;i++){buttons[i].SetResourceReference(Control.BackgroundProperty,pages[i]==page?"AccentSoftBrush":"Layer1Brush");buttons[i].SetResourceReference(Control.BorderBrushProperty,pages[i]==page?"AccentBorderBrush":"BorderBrush");}}
    private void ServersNav_Click(object sender,RoutedEventArgs e)=>ShowPage(ServersPage);
    private void RegisterNav_Click(object sender,RoutedEventArgs e)=>ShowPage(RegisterAccountPage);
    private void BackupNav_Click(object sender,RoutedEventArgs e)=>ShowPage(BackupDatabasePage);
    private void InstallNav_Click(object sender,RoutedEventArgs e)=>ShowPage(InstallDatabasePage);
    private void Db2MediaNav_Click(object sender,RoutedEventArgs e)=>ShowPage(Db2MediaPage);
    private void CleanDatabaseNav_Click(object sender,RoutedEventArgs e)=>ShowPage(CleanFullDatabasePage);
    private void Setup_Click(object sender,RoutedEventArgs e)=>ShowPage(SetupPage);
    private void Settings_Click(object sender,RoutedEventArgs e)=>ShowPage(SettingsPage);
    private void OpenFiles_Click(object sender,RoutedEventArgs e)=>ServerItem.Open(config.RuntimeRoot);
    private async void Refresh_Click(object sender,RoutedEventArgs e)=>await RefreshAsync();
    private void ClearLog_Click(object sender,RoutedEventArgs e)=>LogBox.Clear();
    private void ToggleLog_Click(object sender,RoutedEventArgs e){logVisible=!logVisible;LogBox.Visibility=logVisible?Visibility.Visible:Visibility.Collapsed;ToggleLogButton.Content=logVisible?"Hide":"Show";}
    private void Header_MouseLeftButtonDown(object sender,MouseButtonEventArgs e){if(e.LeftButton==MouseButtonState.Pressed){if(e.ClickCount==2)Maximize_Click(sender,e);else DragMove();}}
    private void Minimize_Click(object sender,RoutedEventArgs e)=>WindowState=WindowState.Minimized;
    private void Maximize_Click(object sender,RoutedEventArgs e)=>WindowState=WindowState==WindowState.Maximized?WindowState.Normal:WindowState.Maximized;
    private void Close_Click(object sender,RoutedEventArgs e)=>Close();
    private void ThemeCycle_Click(object sender,RoutedEventArgs e){config.Dark=!config.Dark;ApplyTheme();try{config.Save();}catch(System.IO.IOException error){ManagerLog.Write(error.Message);}}
    private void ApplyTheme(){foreach(var pair in ThemeColors.Get(config.Dark)){var color=(Color)ColorConverter.ConvertFromString(pair.Value);Application.Current.Resources[pair.Key]=color;Application.Current.Resources[pair.Key.Replace("Color","Brush")]=new SolidColorBrush(color);}ThemeButton.Content="Theme · "+(config.Dark?"Dark":"Light");}
}
