using System.IO;
using System.Text.Json;

namespace VSRO_188.ServerManager;
public sealed class ManagerConfig
{
    public string RuntimeRoot {get;set;}=AppDirectory;
    public string SourceRoot {get;set;}="";
    public bool Dark {get;set;}=true;
    public bool AutoHide {get;set;}=true;
    public DatabaseOptions Database {get;set;}=new();
    public Dictionary<string,string> Paths {get;set;}=new(StringComparer.OrdinalIgnoreCase);
    public static string AppDirectory=>Path.GetDirectoryName(Environment.ProcessPath)??AppContext.BaseDirectory;
    public static string ConfigDirectory=>Path.Combine(AppDirectory,"Config","VSRO_188");
    public static string ConfigPath=>Path.Combine(ConfigDirectory,"settings.json");
    public static ManagerConfig Load()
    {
        ManagerConfig config;
        try{string path=ConfigPath;string legacy=Path.Combine(AppDirectory,"Config","OpenVSROManager","settings.json");if(!File.Exists(path)&&File.Exists(legacy))path=legacy;config=File.Exists(path)?JsonSerializer.Deserialize<ManagerConfig>(File.ReadAllText(path))??new():new();}
        catch(Exception e) when(e is IOException or JsonException){ManagerLog.Write("Cannot load settings: "+e.Message);config=new();}
        config.RuntimeRoot=Path.GetFullPath(config.RuntimeRoot);
        if(!File.Exists(Path.Combine(config.RuntimeRoot,"cluster","cluster.json")))
        {
            var sibling=Path.GetFullPath(Path.Combine(AppDirectory,"..","ServerFiles"));
            if(File.Exists(Path.Combine(sibling,"cluster","cluster.json")))config.RuntimeRoot=sibling;
        }
        config.Paths=new(config.Paths??new(),StringComparer.OrdinalIgnoreCase);
        return config;
    }
    public void Save(){Directory.CreateDirectory(ConfigDirectory);string temp=ConfigPath+".tmp";File.WriteAllText(temp,JsonSerializer.Serialize(this,new JsonSerializerOptions{WriteIndented=true}));File.Move(temp,ConfigPath,true);}
    public string ClusterScript()
    {
        foreach(string candidate in new[]{SourceRoot,Path.Combine(RuntimeRoot,"..","SRC_VSRO_188"),Path.Combine(AppDirectory,"..","..","..")})
        {if(string.IsNullOrWhiteSpace(candidate))continue;string script=Path.GetFullPath(Path.Combine(candidate,"project","cluster.ps1"));if(File.Exists(script))return script;}
        throw new FileNotFoundException("VSRO_188 project/cluster.ps1 was not found. Set the source directory in Settings.");
    }
}
internal static class ManagerLog
{
    public static event Action<string>? Added;
    public static void Write(string message)
    {
        string line=DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss")+"  "+message;
        try{string folder=Path.Combine(ManagerConfig.AppDirectory,"Report","VSRO_188_ServerManager");Directory.CreateDirectory(folder);File.AppendAllText(Path.Combine(folder,DateTime.Now.ToString("yyyy-MM-dd")+".txt"),line+Environment.NewLine);}catch(IOException){}catch(UnauthorizedAccessException){}
        Added?.Invoke(line);
    }
}
internal static class Catalog
{
    public static List<ServerItem> Load(ManagerConfig config)
    {
        var list=new List<ServerItem>();string root=config.RuntimeRoot;
        int enabledCount=8;
        void Add(string key,string name,string role,string path,int port,int index=0)
        {if(config.Paths.TryGetValue(key,out string? custom)&&!string.IsNullOrWhiteSpace(custom))path=custom;list.Add(new(key,name,role,Path.GetFullPath(path),port,index==0||index<=enabledCount,config.AutoHide));}
        string manifest=Path.Combine(root,"cluster","cluster.json");JsonDocument? doc=null;
        try{
            if(File.Exists(manifest))doc=JsonDocument.Parse(File.ReadAllText(manifest));
            if(doc!=null&&doc.RootElement.TryGetProperty("EnabledCount",out var count))enabledCount=count.GetInt32();
            int certPort=doc!=null&&doc.RootElement.TryGetProperty("CertificationPort",out var cp)?cp.GetInt32():32001;
            Add("Certification","Certification Server","Core",Path.Combine(root,"Certificate","CertificationServer.exe"),certPort);
            foreach(var core in new[]{("GlobalManager",15880),("MachineManager",25880),("DownloadServer",15881),("GatewayServer",15779),("FarmManager",15882),("SR_ShardManager",15883)})
                Add(core.Item1,core.Item1.Replace("SR_","").Replace("Manager"," Manager").Replace("Server"," Server"),"Core",Path.Combine(root,core.Item1+".exe"),core.Item2);
            if(doc!=null){
                foreach(var family in new[]{("GameServers","Game","SR_GameServer.exe"),("AgentServers","Agent","AgentServer.exe")})
                    if(doc.RootElement.TryGetProperty(family.Item1,out var array))foreach(var entry in array.EnumerateArray())
                        Add(family.Item2+entry.GetProperty("Index").GetInt32(),family.Item2+" Server "+entry.GetProperty("Index").GetInt32(),family.Item2,Path.Combine(entry.GetProperty("Directory").GetString()!,family.Item3),entry.GetProperty("MyPort").GetInt32(),entry.GetProperty("Index").GetInt32());
            }else{
                Add("Game1","Game Server 1","Game",Path.Combine(root,"SR_GameServer.exe"),15885);
                Add("Agent1","Agent Server 1","Agent",Path.Combine(root,"AgentServer.exe"),15884);
            }
            Add("SMC","SMC","SMC",Path.GetFullPath(Path.Combine(root,"..","SMC","smc_independent.exe")),0);
        }finally{doc?.Dispose();}
        if(list.Select(s=>s.LaunchPath).Distinct(StringComparer.OrdinalIgnoreCase).Count()!=list.Count)throw new InvalidDataException("Two service entries resolve to the same executable path. Correct the paths before starting services.");
        return list;
    }
}
