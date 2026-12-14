using System.Runtime.InteropServices;
using System.Text;

namespace VSRO_188.ServerManager;
internal static class Native
{
    private delegate bool Callback(nint window,nint parameter);
    [DllImport("kernel32.dll")] private static extern nint OpenProcess(uint access,bool inherit,int pid);
    [DllImport("kernel32.dll")] private static extern bool CloseHandle(nint handle);
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode)] private static extern bool QueryFullProcessImageName(nint process,uint flags,StringBuilder path,ref int size);
    [DllImport("user32.dll")] private static extern bool EnumWindows(Callback callback,nint parameter);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(nint window,out int pid);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] private static extern int GetClassName(nint window,StringBuilder text,int size);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] private static extern int GetWindowText(nint window,StringBuilder text,int size);
    [DllImport("user32.dll")] internal static extern bool IsWindowVisible(nint window);
    [DllImport("user32.dll")] private static extern bool ShowWindow(nint window,int command);
    [DllImport("user32.dll")] private static extern bool SetForegroundWindow(nint window);
    private static readonly Dictionary<nint,int> hidden=new();
    internal static string PathOf(int pid)
    {
        nint process=OpenProcess(0x1000,false,pid);if(process==0)return "";
        try{var buffer=new StringBuilder(32768);int length=buffer.Capacity;return QueryFullProcessImageName(process,0,buffer,ref length)?buffer.ToString():"";}finally{CloseHandle(process);}
    }
    internal static bool Hide(int pid)
    {
        bool found=false;
        EnumWindows((window,_)=>{GetWindowThreadProcessId(window,out int current);var name=new StringBuilder(256);GetClassName(window,name,256);
            if(current!=pid)return true;
            var title=new StringBuilder(256);GetWindowText(window,title,256);
            // SMC's Login is its initial window; unrelated error dialogs stay visible.
            bool login=name.ToString()=="#32770"&&title.ToString().Equals("Login",StringComparison.OrdinalIgnoreCase);
            bool main=name.ToString()!="#32770"&&title.Length>0;
            if(main||login){hidden[window]=pid;ShowWindow(window,0);found=true;}return true;},0);
        return found;
    }
    internal static void Show(int pid)
    {
        foreach(var pair in hidden.Where(p=>p.Value==pid).ToArray()){GetWindowThreadProcessId(pair.Key,out int current);if(current==pid){ShowWindow(pair.Key,9);SetForegroundWindow(pair.Key);}hidden.Remove(pair.Key);}
        EnumWindows((window,_)=>{GetWindowThreadProcessId(window,out int current);var title=new StringBuilder(256);GetWindowText(window,title,256);if(current==pid&&title.Length>0){ShowWindow(window,9);SetForegroundWindow(window);}return true;},0);
    }
    internal static void Restore(){foreach(int pid in hidden.Values.Distinct().ToArray())Show(pid);}
}
