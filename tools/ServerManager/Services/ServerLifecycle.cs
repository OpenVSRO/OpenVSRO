namespace VSRO_188.ServerManager;

// Called on the manager dispatcher. Close All owns the interval from cancellation
// through the final shutdown sweep, including continuations after script exit.
internal sealed class ServerLifecycle
{
    private Task startTask=Task.CompletedTask;
    private Task closeTask=Task.CompletedTask;
    private CancellationTokenSource? startCancellation;
    public bool IsStarting=>!startTask.IsCompleted;
    public bool IsStopping=>!closeTask.IsCompleted;
    public bool IsBusy=>IsStarting||IsStopping;

    public Task StartAsync(Func<CancellationToken,Task> start)
    {
        if(IsBusy)return Task.CompletedTask;
        var cancellation=new CancellationTokenSource();startCancellation=cancellation;
        return startTask=RunStartAsync(start,cancellation);
    }
    private async Task RunStartAsync(Func<CancellationToken,Task> start,CancellationTokenSource cancellation)
    {
        await Task.Yield();
        try{cancellation.Token.ThrowIfCancellationRequested();await start(cancellation.Token);cancellation.Token.ThrowIfCancellationRequested();}
        catch(OperationCanceledException) when(cancellation.IsCancellationRequested){}
        finally{startCancellation=null;cancellation.Dispose();}
    }
    public void CancelStart()=>startCancellation?.Cancel();
    public Task CloseAllAsync(Func<Task> stop)
    {
        if(IsStopping)return closeTask;
        CancelStart();
        return closeTask=RunCloseAsync(startTask,stop);
    }
    private static async Task RunCloseAsync(Task start,Func<Task> stop)
    {
        await Task.Yield();
        // A startup failure must not prevent shutdown of already started services.
        try{await start;}catch{}
        await stop();
    }
}

internal static class ServerStartupOrder
{
    internal static int Rank(string key)=>key switch{
        "Certification"=>0,"GlobalManager"=>1,"MachineManager"=>2,"DownloadServer"=>3,
        "GatewayServer"=>4,"FarmManager"=>5,"SR_ShardManager"=>6,"SMC"=>300,
        _ when key.StartsWith("Agent",StringComparison.Ordinal)&&int.TryParse(key[5..],out int index)=>100+index,
        _ when key.StartsWith("Game",StringComparison.Ordinal)&&int.TryParse(key[4..],out int index)=>200+index,
        _=>400};
    internal static IEnumerable<ServerItem> Ordered(IEnumerable<ServerItem> services)=>services.OrderBy(s=>Rank(s.Key));
}
