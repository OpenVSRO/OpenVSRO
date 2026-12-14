using System.IO;
using System.Text.Json;
using System.Windows;
using System.Windows.Interop;
using System.Windows.Media;

namespace VSRO_188.ServerManager;
public partial class App : Application
{
    private Mutex? instance;
    internal static bool SmokeTest { get; private set; }
    protected override async void OnStartup(StartupEventArgs e)
    {
        base.OnStartup(e);RenderOptions.ProcessRenderMode=RenderMode.SoftwareOnly;
        string? lifecycleReport=Argument(e.Args,"--lifecycle-self-test");
        if(lifecycleReport!=null){ShutdownMode=ShutdownMode.OnExplicitShutdown;Shutdown(await LifecycleSelfTest.Run(lifecycleReport));return;}
        string? databaseReport=Argument(e.Args,"--database-self-test");
        if(databaseReport!=null){ShutdownMode=ShutdownMode.OnExplicitShutdown;Shutdown(await DatabaseSelfTest.Run(databaseReport));return;}
        string? policyReport=Argument(e.Args,"--window-policy-test");
        if(policyReport!=null){WindowPolicyTest.Run(policyReport);Shutdown(0);return;}
        SmokeTest=e.Args.Contains("--startup-smoke-test");
        var config=ManagerConfig.Load();
        string? root=Argument(e.Args,"--root");if(root!=null)config.RuntimeRoot=Path.GetFullPath(root);
        string id=Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(System.Text.Encoding.UTF8.GetBytes(config.RuntimeRoot.ToLowerInvariant())))[..16];
        instance=new Mutex(true,"Local\\VSRO_188.ServerManager."+id,out bool first);
        if(!first){Shutdown(0);return;}
        DispatcherUnhandledException+=(_,args)=>{ManagerLog.Write(args.Exception.ToString());Native.Restore();Shutdown(1);};
        var window=new MainWindow(config);MainWindow=window;
        var area=SystemParameters.WorkArea;window.Width=Math.Min(window.Width,area.Width);window.Height=Math.Min(window.Height,area.Height);
        window.Show();
        if(SmokeTest)window.ContentRendered+=async(_,_)=>{
            string report=Argument(e.Args,"--startup-smoke-test")??Path.Combine(ManagerConfig.ConfigDirectory,"smoke.json");
            try{await window.RefreshAsync();var countDialog=new AgentGameCountWindow(window.Services.Count(s=>s.Role=="Game"&&s.Enabled),_=>Task.FromResult(false)){Owner=window};countDialog.Show();countDialog.UpdateLayout();countDialog.Close();var result=new{Success=window.IsLoaded,Architecture=System.Runtime.InteropServices.RuntimeInformation.ProcessArchitecture.ToString(),Runtime=config.RuntimeRoot,Services=window.Services.Count,Running=window.Services.Count(s=>s.IsRunning),GameServers=window.Services.Count(s=>s.Role=="Game"),Agents=window.Services.Count(s=>s.Role=="Agent"),EnabledGames=window.Services.Count(s=>s.Role=="Game"&&s.Enabled),EnabledAgents=window.Services.Count(s=>s.Role=="Agent"&&s.Enabled),AutoHide=config.AutoHide,CountDialogLoaded=true,Paths=window.Services.Select(s=>new{s.Key,s.LaunchPath,s.Port,s.Enabled}),Framework=System.Runtime.InteropServices.RuntimeInformation.FrameworkDescription};Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(report))!);File.WriteAllText(report,JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true}));Shutdown(0);}
            catch(Exception error){ManagerLog.Write(error.ToString());Shutdown(1);}
        };
    }
    private static string? Argument(string[] args,string key){int i=Array.IndexOf(args,key);return i>=0&&i+1<args.Length?args[i+1]:null;}
    protected override void OnExit(ExitEventArgs e){Native.Restore();instance?.Dispose();base.OnExit(e);}
}
