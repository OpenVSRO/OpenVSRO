using System.IO;
using System.Text.Json;

namespace VSRO_188.ServerManager;
internal static class LifecycleSelfTest
{
    internal static async Task<int> Run(string report)
    {
        var checks=new List<string>();var failures=new List<string>();
        void Check(bool value,string name){if(!value)throw new InvalidOperationException(name);checks.Add(name);}
        TaskCompletionSource Signal()=>new(TaskCreationOptions.RunContinuationsAsynchronously);
        try{
            var lifecycle=new ServerLifecycle();var entered=Signal();var release=Signal();int launches=0,stops=0,remaining=0;
            Task start=lifecycle.StartAsync(async token=>{
                entered.SetResult();await release.Task; // A launch already submitted to Windows cannot be canceled.
                launches++;remaining++;token.ThrowIfCancellationRequested();launches++; // Must never launch the next EXE.
            });
            await entered.Task;
            Task close=lifecycle.CloseAllAsync(()=>{stops++;remaining=0;return Task.CompletedTask;});
            Task duplicate=lifecycle.CloseAllAsync(()=>throw new InvalidOperationException("Duplicate shutdown"));
            await lifecycle.StartAsync(_=>{launches+=100;return Task.CompletedTask;});
            Check(ReferenceEquals(close,duplicate)&&lifecycle.IsStopping&&stops==0,"Close All is single-flight and waits for in-flight startup");
            release.SetResult();await close;await start;
            Check(launches==1&&stops==1&&remaining==0&&!lifecycle.IsBusy,"Cancellation blocks the next EXE and shutdown catches the in-flight launch");

            entered=Signal();release=Signal();bool smc=false;
            start=lifecycle.StartAsync(async token=>{entered.SetResult();await release.Task;token.ThrowIfCancellationRequested();smc=true;});
            await entered.Task;close=lifecycle.CloseAllAsync(()=>Task.CompletedTask);release.SetResult();await close;await start;
            Check(!smc,"Cancel after script exit prevents a late SMC launch");

            entered=Signal();release=Signal();
            close=lifecycle.CloseAllAsync(async()=>{entered.SetResult();await release.Task;});await entered.Task;
            await lifecycle.StartAsync(_=>{launches+=100;return Task.CompletedTask;});release.SetResult();await close;
            Check(launches==1,"Start is blocked throughout shutdown and its final sweep");
            await lifecycle.StartAsync(_=>{launches++;return Task.CompletedTask;});
            Check(launches==2&&!lifecycle.IsBusy,"A deliberate new Start works after Close All completes");

            start=lifecycle.StartAsync(_=>throw new InvalidOperationException("Expected startup failure"));
            try{await start;}catch(InvalidOperationException){}
            await lifecycle.CloseAllAsync(()=>{stops++;return Task.CompletedTask;});
            Check(stops==2,"Startup failure does not prevent Close All");

            var unordered=new[]{"Game2","SMC","Agent2","SR_ShardManager","Certification","GlobalManager","FarmManager","MachineManager","DownloadServer","Game1","GatewayServer","Agent1"};
            var expected=new[]{"Certification","GlobalManager","MachineManager","DownloadServer","GatewayServer","FarmManager","SR_ShardManager","Agent1","Agent2","Game1","Game2","SMC"};
            Check(unordered.OrderBy(ServerStartupOrder.Rank).SequenceEqual(expected),"Qadron order: core, sorted Agents, sorted GameServers, SMC");
        }catch(Exception error){failures.Add(error.ToString());}
        Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(report))!);
        File.WriteAllText(report,JsonSerializer.Serialize(new{Success=failures.Count==0,RealServicesStarted=false,Checks=checks,Failures=failures},new JsonSerializerOptions{WriteIndented=true}));
        return failures.Count==0?0:1;
    }
}
