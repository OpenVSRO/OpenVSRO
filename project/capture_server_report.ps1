[CmdletBinding()]
param(
    [string]$ServerDirectory = (Join-Path (Split-Path $PSScriptRoot -Parent) '..\ServerFiles'),
    [ValidateSet('All','AgentServer','DownloadServer','FarmManager','GatewayServer','GlobalManager','MachineManager','SR_GameServer','SR_ShardManager')]
    [string]$Name = 'All'
)
$ErrorActionPreference = 'Stop'
$directory = (Resolve-Path -LiteralPath $ServerDirectory).Path.TrimEnd('\')
$report = Join-Path $directory 'Report'
New-Item -ItemType Directory -Path $report -Force | Out-Null
if (-not ('OpenVsroLocalDump' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Diagnostics;
using System.Runtime.InteropServices;
public static class OpenVsroLocalDump {
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern IntPtr LoadLibrary(string path);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern IntPtr GetProcAddress(IntPtr module, string name);
    [DllImport("kernel32.dll")] static extern bool FreeLibrary(IntPtr module);
    [UnmanagedFunctionPointer(CallingConvention.Winapi, SetLastError=true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    delegate bool WriteDump(IntPtr process, uint pid, IntPtr file, uint flags,
        IntPtr exception, IntPtr streams, IntPtr callback);
    public static int Capture(int pid, string path) {
        IntPtr library=LoadLibrary(Path.Combine(Environment.SystemDirectory,"dbghelp.dll"));
        if(library==IntPtr.Zero) return Marshal.GetLastWin32Error();
        try {
            IntPtr address=GetProcAddress(library,"MiniDumpWriteDump");
            if(address==IntPtr.Zero) return Marshal.GetLastWin32Error();
            WriteDump write=(WriteDump)Marshal.GetDelegateForFunctionPointer(address,typeof(WriteDump));
            using(Process process=Process.GetProcessById(pid))
            using(FileStream file=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.Read)) {
                bool success=write(process.Handle,(uint)pid,file.SafeFileHandle.DangerousGetHandle(),
                    0x1000,IntPtr.Zero,IntPtr.Zero,IntPtr.Zero);
                int error=success ? 0 : Marshal.GetLastWin32Error();
                file.Flush(); return error;
            }
        } finally {FreeLibrary(library);}
    }
}
'@
}
$names = @('AgentServer','DownloadServer','FarmManager','GatewayServer','GlobalManager','MachineManager','SR_GameServer','SR_ShardManager')
if ($Name -ne 'All') { $names = @($Name) }
$found = 0
$failed = 0
foreach ($process in @(Get-Process -Name $names -ErrorAction SilentlyContinue)) {
    if (-not $process.Path -or (Split-Path $process.Path -Parent) -ine $directory) { continue }
    $found++
    $base = Join-Path $report ($process.ProcessName+'-hang-'+$process.Id+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    $text = @(
        'CaptureType: live process snapshot (also works when the window is frozen)',
        ('Time: '+(Get-Date -Format o)), ('Executable: '+$process.Path),
        ('Process: '+$process.Id), ('Responding: '+$process.Responding),
        ('CPUSeconds: '+$process.CPU), ('WorkingSet: '+$process.WorkingSet64),
        ('Threads: '+$process.Threads.Count), ('Dump: '+$base+'.dmp')
    )
    try {
        $errorCode = [OpenVsroLocalDump]::Capture($process.Id, $base+'.dmp')
        $text += 'DumpWin32Error: '+$errorCode
        if ($errorCode) { $failed++; $text += 'DumpStatus: failed' }
        else { $text += 'DumpStatus: written' }
    } catch {
        $failed++
        $text += 'DumpStatus: failed'
        $text += 'ErrorType: '+$_.Exception.GetType().FullName
    }
    $text | Set-Content -LiteralPath ($base+'.txt') -Encoding UTF8
    Write-Output ($base+'.txt')
}
if (-not $found) { Write-Output 'No matching server process is running in this directory.'; exit 2 }
if ($failed) { Write-Output "$failed dump capture(s) failed; see their text reports."; exit 1 }
Write-Output "Captured $found local server report(s) and dump(s)."
