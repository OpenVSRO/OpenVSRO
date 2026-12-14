using System.Diagnostics;
using System.IO;
using System.Text.Json;
using System.Windows;
using System.Windows.Interop;

namespace VSRO_188.ServerManager;
internal static class WindowPolicyTest
{
    // Exercises only windows owned by this short-lived test process.
    internal static void Run(string report)
    {
        var fixture=new Window{Title="VSRO188 window policy fixture",Width=320,Height=160,ShowInTaskbar=false};fixture.Show();
        nint handle=new WindowInteropHelper(fixture).Handle;
        using var process=Process.GetCurrentProcess();
        var service=new ServerItem("fixture","Fixture","Game",Environment.ProcessPath!,0,true,true);
        var sample=new ProcessInfo(process.Id,process.WorkingSet64,process.TotalProcessorTime,process.StartTime.ToUniversalTime());
        service.Apply(sample);bool hidden=!Native.IsWindowVisible(handle);
        service.ToggleVisibilityCommand.Execute(null);bool shown=Native.IsWindowVisible(handle);
        service.Apply(sample);bool respected=Native.IsWindowVisible(handle);
        service.ToggleVisibilityCommand.Execute(null);Native.Restore();bool restored=Native.IsWindowVisible(handle);
        if(!hidden||!shown||!respected||!restored)throw new InvalidOperationException("Automatic-hide or manual-show window policy failed.");
        Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(report))!);
        File.WriteAllText(report,JsonSerializer.Serialize(new{Success=true,AutomaticHide=hidden,ManualShow=shown,ManualShowRetained=respected,Restored=restored}));
        fixture.Close();
    }
}
