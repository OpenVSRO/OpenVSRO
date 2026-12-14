using System.IO;
using System.Windows;
using System.Windows.Controls;
using Microsoft.Win32;

namespace VSRO_188.ServerManager.Views;
public partial class DatabaseToolsView : UserControl
{
    public string Mode {get;set;}="Backup";
    private DatabaseOptions options=new();
    private Func<bool> canMaintain=()=>false;
    private Func<bool> canBegin=()=>true;
    private Action<bool> busyChanged=_=>{};
    private CancellationTokenSource? cancellation;
    private CleanupPlan? plan;
    private List<DatabaseChoice> choices=new();
    public DatabaseToolsView(){InitializeComponent();Loaded+=(_,_)=>Reload();IsVisibleChanged+=(_,_)=>{if(IsVisible)Reload();};}
    public void Configure(DatabaseOptions settings,Func<bool> allowMaintenance,Action<bool> busy,Func<bool> allowOperation){options=settings;canMaintain=allowMaintenance;busyChanged=busy;canBegin=allowOperation;}
    private void Reload()
    {
        if(cancellation!=null)return;HostBox.Text=options.Host;WindowsAuth.IsChecked=options.IntegratedSecurity;UserBox.Text=options.User;PasswordInput.Password=options.Password;
        choices=options.Names.Select(n=>new DatabaseChoice(n)).ToList();DatabaseList.ItemsSource=choices;TargetDatabase.ItemsSource=options.Names;if(string.IsNullOrWhiteSpace(TargetDatabase.Text))TargetDatabase.Text=options.Shard;
        Heading.Text=Mode=="Install"?"Install Database":Mode=="Clean"?"Clean Full Database":"Backup Database";
        Subtitle.Text=Mode=="Install"?"Restore a .bak into a new database or explicitly replace an existing database.":Mode=="Clean"?"Your supplied query with schema checks, dependency handling and transaction rollback.":"SQL Server COPY_ONLY backups with checksum and restore verification.";
        BackupPanel.Visibility=Mode=="Backup"?Visibility.Visible:Visibility.Collapsed;InstallPanel.Visibility=Mode=="Install"?Visibility.Visible:Visibility.Collapsed;CleanPanel.Visibility=Mode=="Clean"?Visibility.Visible:Visibility.Collapsed;
        ExecuteButton.Content=Mode=="Install"?"Install / restore":Mode=="Clean"?"Clean database":"Create backup";
        AuthenticationChanged(this,new RoutedEventArgs());
    }
    private void UpdateConnection(){options.Host=HostBox.Text.Trim();options.IntegratedSecurity=WindowsAuth.IsChecked==true;options.User=UserBox.Text.Trim();options.Password=PasswordInput.Password;}
    private void ConnectionChanged(object sender,TextChangedEventArgs e){plan=null;if(ConnectionStatus!=null)ConnectionStatus.Text="Not tested";}
    private void PasswordChanged(object sender,RoutedEventArgs e){plan=null;}
    private void AuthenticationChanged(object sender,RoutedEventArgs e){if(UserBox==null||PasswordInput==null)return;UserBox.IsEnabled=PasswordInput.IsEnabled=WindowsAuth.IsChecked!=true;plan=null;}
    private void Log(string text){Output.AppendText(DateTime.Now.ToString("HH:mm:ss")+"  "+text+Environment.NewLine);Output.ScrollToEnd();ManagerLog.Write(text);}
    private async Task Run(Func<CancellationToken,Task> execute)
    {
        if(cancellation!=null||App.SmokeTest)return;if(!canBegin()){Log("Wait for the cluster operation to finish.");return;}cancellation=new();busyChanged(true);ConnectionInputs.IsEnabled=OperationInputs.IsEnabled=ExecuteButton.IsEnabled=false;CancelButton.IsEnabled=true;
        try{UpdateConnection();await execute(cancellation.Token);}
        catch(OperationCanceledException){Log("Operation canceled; uncommitted cleanup changes were rolled back.");}
        catch(Exception error){Log("ERROR: "+error.Message);ConnectionStatus.Text="Operation failed";}
        finally{cancellation.Dispose();cancellation=null;busyChanged(false);ConnectionInputs.IsEnabled=OperationInputs.IsEnabled=ExecuteButton.IsEnabled=true;CancelButton.IsEnabled=false;}
    }
    private async void TestConnection(object sender,RoutedEventArgs e)=>await Run(async token=>{var info=await DatabaseService.InspectAsync(options,token);ConnectionStatus.Text="Connected · "+options.Host;if(string.IsNullOrWhiteSpace(BackupDirectory.Text))BackupDirectory.Text=info.BackupPath;Log("Connected. Available databases: "+string.Join(", ",info.Databases));});
    private async void PreviewCleanup(object sender,RoutedEventArgs e)=>await Run(async token=>{plan=await DatabaseService.PlanCleanupAsync(options,token);Output.Text=plan.Describe();});
    private async void ExecuteOperation(object sender,RoutedEventArgs e)
    {
        if(Mode!="Backup"&&!canMaintain()){Log("Close every managed server executable, including SMC, before database maintenance.");return;}
        if(Mode=="Clean"){
            if(plan==null){Log("Preview the cleanup tables first.");return;}
        }
        await Run(async token=>{
            var progress=new Progress<string>(Log);
            if(Mode=="Backup"){var selected=choices.Where(c=>c.Selected).Select(c=>c.Name).ToArray();if(selected.Length==0)throw new InvalidOperationException("Select at least one database.");await DatabaseService.BackupAsync(options,selected,BackupDirectory.Text,progress,token);}
            else if(Mode=="Install")await DatabaseService.RestoreAsync(options,BackupFile.Text,TargetDatabase.Text.Trim(),ReplaceDatabase.IsChecked==true,BackupDirectory.Text,progress,token);
            else{var current=await DatabaseService.PlanCleanupAsync(options,token);if(current.Describe()!=plan!.Describe())throw new InvalidOperationException("The schema or cleanup plan changed. Preview it again.");await DatabaseService.CleanAsync(options,current,BackupDirectory.Text,progress,token);plan=null;}
        });
    }
    private void BrowseBackup(object sender,RoutedEventArgs e){var dialog=new OpenFileDialog{Filter="SQL backups (*.bak)|*.bak|All files|*.*",CheckFileExists=true};if(dialog.ShowDialog()==true)BackupFile.Text=dialog.FileName;}
    private void BrowseFolder(object sender,RoutedEventArgs e){var dialog=new OpenFolderDialog{Title="SQL Server backup directory"};if(dialog.ShowDialog()==true)BackupDirectory.Text=dialog.FolderName;}
    private void CancelOperation(object sender,RoutedEventArgs e)=>cancellation?.Cancel();
}
