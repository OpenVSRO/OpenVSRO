using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Input;

namespace VSRO_188.ServerManager;
public sealed class ServerItem : INotifyPropertyChanged
{
    public string Key {get;}
    public string DisplayName {get;}
    public string Role {get;}
    public string LaunchPath {get;set;}
    public int Port {get;}
    public int Pid {get;private set;}
    public bool IsRunning=>Pid>0;
    public bool Enabled {get;}
    public bool AutoHide {get;private set;}
    public bool IsSlotEnabled=>Enabled&&File.Exists(LaunchPath);
    public bool IsSlotLocked=>!IsSlotEnabled;
    public bool CanStop=>IsRunning;
    public bool CanToggleVisibility=>IsRunning;
    public string StateKey=>health?.State=="Error"?"Closed":IsRunning?(health?.State=="Loading"?"Starting":health?.State=="Offline"?"Stopped":"Running"):"Stopped";
    public string StatusText=>!Enabled?"Disabled":health?.State=="Error"?"Error":IsRunning?health?.State??"Running":"Offline";
    public string StatusHint=>LaunchPath+"\nPort "+Port+(Pid>0?" · PID "+Pid:"")+(health==null?"":"\n"+health.Phase+": "+health.Detail+"\nDatabase: "+health.Database);
    public string VisibilityText=>hidden?"Show":"Hide";
    public string StartText=>IsRunning?"Restart":"Start";
    public string UptimeText {get;private set;}="00:00:00";
    public string CpuText {get;private set;}="0%";
    public double CpuMeterPercent {get;private set;}
    public string MemoryText {get;private set;}="0 MB";
    public string SystemMemoryUsedText=>SystemMetricsService.FormatBytes(SystemMetricsService.GetMemorySnapshot().UsedBytes);
    public double MemoryPercentOfSystem=>SystemMetricsService.GetMemorySnapshot().TotalBytes is ulong total&&total>0?Math.Clamp(MemoryBytes/(double)total*100,0,100):0;
    public Func<bool> OperationAllowed {get;set;}=()=>true;
    private bool busy;
    public long MemoryBytes {get;private set;}
    private bool hidden;
    private bool autoHidePending;
    private TimeSpan previousCpu;
    private int previousPid;
    private DateTime previousTime=DateTime.UtcNow;
    private HealthInfo? health;
    public ICommand StartCommand {get;}
    public ICommand StopCommand {get;}
    public ICommand ToggleVisibilityCommand {get;}
    public ICommand OpenCommand {get;}
    public event PropertyChangedEventHandler? PropertyChanged;
    public ServerItem(string key,string name,string role,string path,int port,bool enabled=true,bool autoHide=true)
    {Key=key;DisplayName=name;Role=role;LaunchPath=path;Port=port;Enabled=enabled;AutoHide=autoHide;StartCommand=new AsyncActionCommand(StartAsync,()=>IsSlotEnabled&&!busy&&OperationAllowed());StopCommand=new AsyncActionCommand(StopServiceAsync,()=>IsRunning&&!busy&&OperationAllowed());ToggleVisibilityCommand=new ActionCommand(ToggleVisibility);OpenCommand=new ActionCommand(()=>Open(Path.GetDirectoryName(LaunchPath)!));}
    internal void Apply(ProcessInfo? sample)
    {
        DateTime now=DateTime.UtcNow;Pid=sample?.Pid??0;MemoryBytes=sample?.Memory??0;
        if(sample!=null)health=sample.Health;
        else if(previousPid>0)health=ProcessMonitor.Health(LaunchPath,previousPid)??health;
        else if(health?.State!="Error")health=null;
        if(Pid!=previousPid){hidden=false;autoHidePending=AutoHide;previousCpu=sample?.Cpu??TimeSpan.Zero;}
        if(!App.SmokeTest&&Pid>0&&autoHidePending&&Native.Hide(Pid)){hidden=true;autoHidePending=false;}
        CpuMeterPercent=sample==null?0:Math.Clamp((sample.Cpu-previousCpu).TotalSeconds/Math.Max(.01,(now-previousTime).TotalSeconds)/Environment.ProcessorCount*100,0,100);
        CpuText=CpuMeterPercent.ToString("N1")+"%";MemoryText=(MemoryBytes/1048576d).ToString("N0")+" MB";
        UptimeText=sample==null?"00:00:00":((int)(now-sample.Started).TotalHours).ToString("00")+":"+(now-sample.Started).ToString(@"mm\:ss");
        previousCpu=sample?.Cpu??TimeSpan.Zero;previousPid=Pid;previousTime=now;
        PropertyChanged?.Invoke(this,new PropertyChangedEventArgs(null));
    }
    private async Task StartAsync()
    {
        if(App.SmokeTest||busy||!OperationAllowed())return;
        if(!Enabled)throw new InvalidOperationException("This instance is disabled in certification. Change Agent / GameServer Count first.");
        if(IsRunning)await StopServiceAsync();
        if(!OperationAllowed())return;
        await StartServiceAsync(CancellationToken.None);
    }
    internal Task StartServiceAsync(CancellationToken token)
    {
        token.ThrowIfCancellationRequested();
        if(IsRunning)return Task.CompletedTask;
        if(!File.Exists(LaunchPath))throw new FileNotFoundException("Service executable was not found.",LaunchPath);
        Process.Start(new ProcessStartInfo(LaunchPath){WorkingDirectory=Path.GetDirectoryName(LaunchPath),UseShellExecute=true,WindowStyle=Role=="Core"&&Key=="Certification"?ProcessWindowStyle.Hidden:ProcessWindowStyle.Normal});
        ManagerLog.Write("Start requested: "+DisplayName+" · "+LaunchPath);
        return Task.CompletedTask;
    }
    public async Task StopServiceAsync()
    {
        if(App.SmokeTest||!IsRunning)return;
        busy=true;CommandManager.InvalidateRequerySuggested();
        try{
            using var process=Process.GetProcessById(Pid);
            if(!string.Equals(Native.PathOf(process.Id),LaunchPath,StringComparison.OrdinalIgnoreCase))throw new InvalidOperationException("The selected process no longer matches this instance.");
            if(process.CloseMainWindow()){using var deadline=new CancellationTokenSource(TimeSpan.FromSeconds(3));try{await process.WaitForExitAsync(deadline.Token);}catch(OperationCanceledException){}}
            if(!process.HasExited){process.Kill();await process.WaitForExitAsync();}
            ManagerLog.Write("Stopped: "+DisplayName);Pid=0;PropertyChanged?.Invoke(this,new PropertyChangedEventArgs(null));
        }catch(ArgumentException){Pid=0;}finally{busy=false;CommandManager.InvalidateRequerySuggested();}
    }
    public void Show(){if(!IsRunning)return;autoHidePending=false;hidden=false;Native.Show(Pid);PropertyChanged?.Invoke(this,new PropertyChangedEventArgs(nameof(VisibilityText)));}
    public void Hide(){if(!IsRunning)return;autoHidePending=false;hidden=Native.Hide(Pid);PropertyChanged?.Invoke(this,new PropertyChangedEventArgs(nameof(VisibilityText)));}
    private void ToggleVisibility(){if(!IsRunning)return;autoHidePending=false;hidden=!hidden;if(hidden)Native.Hide(Pid);else Native.Show(Pid);PropertyChanged?.Invoke(this,new PropertyChangedEventArgs(nameof(VisibilityText)));}
    public void SetAutoHide(bool enabled){AutoHide=enabled;autoHidePending=enabled&&IsRunning;}
    internal static void Open(string path){if(File.Exists(path)||Directory.Exists(path))Process.Start(new ProcessStartInfo(path){UseShellExecute=true});else ManagerLog.Write("Path does not exist: "+path);}
}
internal sealed class ActionCommand(Action action) : ICommand
{
    public event EventHandler? CanExecuteChanged {add{} remove{}}
    public bool CanExecute(object? parameter)=>true;
    public void Execute(object? parameter){try{action();}catch(Exception error){ManagerLog.Write(error.Message);}}
}
internal sealed class AsyncActionCommand(Func<Task> action,Func<bool> enabled) : ICommand
{
    private bool executing;
    public event EventHandler? CanExecuteChanged {add=>CommandManager.RequerySuggested+=value;remove=>CommandManager.RequerySuggested-=value;}
    public bool CanExecute(object? parameter)=>!executing&&enabled();
    public async void Execute(object? parameter){if(!CanExecute(parameter))return;executing=true;CommandManager.InvalidateRequerySuggested();try{await action();}catch(Exception error){ManagerLog.Write(error.ToString());}finally{executing=false;CommandManager.InvalidateRequerySuggested();}}
}
internal sealed record HealthInfo(string State,string Phase,string Detail,string Database);
internal sealed record ProcessInfo(int Pid,long Memory,TimeSpan Cpu,DateTime Started,HealthInfo? Health=null);
internal static class ProcessMonitor
{
    public static HealthInfo? Health(string executable,int pid)
    {
        string path=Path.Combine(Path.GetDirectoryName(executable)!,"Report",Path.GetFileName(executable)+"-"+pid+".health");
        try{
            using var stream=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete);if(stream.Length>8192)return null;
            using var reader=new StreamReader(stream);var fields=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
            while(reader.ReadLine() is string line){int split=line.IndexOf('=');if(split>0)fields[line[..split]]=line[(split+1)..];}
            if(!int.TryParse(fields.GetValueOrDefault("PID"),out int recorded)||recorded!=pid)return null;
            string? state=fields.GetValueOrDefault("State");if(state is not ("Loading" or "Ready" or "Offline" or "Error"))return null;
            return new(state,fields.GetValueOrDefault("Phase", ""),fields.GetValueOrDefault("Detail", ""),fields.GetValueOrDefault("Database", ""));
        }catch(IOException){return null;}catch(UnauthorizedAccessException){return null;}
    }
    public static Dictionary<string,ProcessInfo> Sample(IReadOnlyList<ServerItem> services)
    {
        var paths=services.Select(s=>s.LaunchPath).ToHashSet(StringComparer.OrdinalIgnoreCase);
        var names=services.Select(s=>Path.GetFileNameWithoutExtension(s.LaunchPath)).ToHashSet(StringComparer.OrdinalIgnoreCase);
        var result=new Dictionary<string,ProcessInfo>(StringComparer.OrdinalIgnoreCase);
        foreach(var process in Process.GetProcesses())using(process)try{
            if(!names.Contains(process.ProcessName))continue;string path=Native.PathOf(process.Id);
            if(!paths.Contains(path))continue;
            if(result.ContainsKey(path))throw new InvalidOperationException("Multiple processes match the same configured instance: "+path);
            result[path]=new(process.Id,process.WorkingSet64,process.TotalProcessorTime,process.StartTime.ToUniversalTime(),Health(path,process.Id));
        }catch(Win32Exception){}catch(ArgumentException){}catch(InvalidOperationException) when(process.HasExited){}
        return result;
    }
}
