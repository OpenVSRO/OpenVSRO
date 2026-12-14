using System.Globalization;
using System.Reflection;
using System.Text.RegularExpressions;
using System.IO;
using System.Text.Json.Serialization;
using Microsoft.Data.SqlClient;

namespace VSRO_188.ServerManager;
public sealed class DatabaseOptions
{
    public string Host {get;set;}=@".\SQLSERVER";
    public bool IntegratedSecurity {get;set;}=true;
    public string User {get;set;}="sa";
    [JsonIgnore] public string Password {get;set;}="";
    public string Account {get;set;}="SRO_VT_ACCOUNT";
    public string Shard {get;set;}="SRO_VT_SHARD";
    public string Log {get;set;}="Log_DB";
    public string System {get;set;}="SRO_VT_SYSTEM";
    public string Certification {get;set;}="SRO_VT_CERTIFICATION";
    [JsonIgnore] public string[] Names=>new[]{Account,Shard,Log,System,Certification};
    public SqlConnection Connection()
    {
        var builder=new SqlConnectionStringBuilder{DataSource=Host,InitialCatalog="master",IntegratedSecurity=IntegratedSecurity,Encrypt=SqlConnectionEncryptOption.Optional,TrustServerCertificate=true,ConnectTimeout=10,ApplicationName="VSRO_188 Server Files Manager"};
        if(!IntegratedSecurity){builder.UserID=User;builder.Password=Password;}
        return new(builder.ConnectionString);
    }
}
public sealed record DatabaseChoice(string Name){public bool Selected{get;set;}=true;}
public sealed record CleanCommand(string Database,string Object,string Sql,string Kind);
public sealed record ForeignKey(string Database,string Schema,string Table,string Name,bool Trusted);
public sealed record IdentityReset(string Database,string Table,decimal Value);
public sealed class CleanupPlan
{
    public List<CleanCommand> Commands {get;}=new();
    public List<CleanCommand> Dependencies {get;}=new();
    public List<ForeignKey> Constraints {get;}=new();
    public List<IdentityReset> Identities {get;}=new();
    public List<string> Skipped {get;}=new();
    public string[] Databases=>Commands.Select(c=>c.Database).Distinct(StringComparer.OrdinalIgnoreCase).ToArray();
    public string Describe()=>"Databases: "+string.Join(", ",Databases)+"\nScript operations: "+Commands.Count+"\nAdditional dependent player tables: "+Dependencies.Count+"\nMissing optional objects skipped: "+Skipped.Count+"\n\n"+
        string.Join("\n",Dependencies.Select(c=>"DEPENDENCY  "+c.Database+".dbo."+c.Object).Concat(Commands.Select(c=>c.Kind+"  "+c.Database+".dbo."+c.Object)).Concat(Skipped.Select(s=>"SKIP  "+s)));
}
public static class DatabaseService
{
    public static string Identifier(string name)
    {if(string.IsNullOrWhiteSpace(name)||!Regex.IsMatch(name,@"^[A-Za-z_][A-Za-z0-9_]{0,127}$"))throw new InvalidOperationException("Invalid SQL identifier: "+name);return "["+name+"]";}
    private static string Literal(string text)=>"N'"+text.Replace("'","''")+"'";
    private static void UserDatabase(string name){Identifier(name);if(new[]{"master","model","msdb","tempdb"}.Contains(name,StringComparer.OrdinalIgnoreCase))throw new InvalidOperationException("System databases cannot be modified.");}
    private static SqlCommand Command(SqlConnection connection,string sql,SqlTransaction? transaction=null)
        =>new(sql,connection,transaction){CommandTimeout=0};
    private static async Task<object?> Scalar(SqlConnection connection,string sql,CancellationToken token,SqlTransaction? transaction=null)
    {using var command=Command(connection,sql,transaction);return await command.ExecuteScalarAsync(token);}
    public static async Task<(List<string> Databases,string BackupPath)> InspectAsync(DatabaseOptions options,CancellationToken token)
    {
        await using var connection=options.Connection();await connection.OpenAsync(token);
        var databases=new List<string>();using(var command=Command(connection,"SELECT name FROM sys.databases WHERE state=0 AND database_id>4 ORDER BY name"))using(var reader=await command.ExecuteReaderAsync(token))while(await reader.ReadAsync(token))databases.Add(reader.GetString(0));
        string path=Convert.ToString(await Scalar(connection,"SELECT CONVERT(nvarchar(4000),SERVERPROPERTY('InstanceDefaultBackupPath'))",token))??"";
        return(databases,path);
    }
    public static async Task<List<string>> BackupAsync(DatabaseOptions options,IEnumerable<string> databases,string directory,IProgress<string>? log,CancellationToken token)
    {
        await using var connection=options.Connection();await connection.OpenAsync(token);return await Backup(connection,databases,directory,log,token);
    }
    private static async Task<List<string>> Backup(SqlConnection connection,IEnumerable<string> databases,string directory,IProgress<string>? log,CancellationToken token)
    {
        if(string.IsNullOrWhiteSpace(directory))directory=Convert.ToString(await Scalar(connection,"SELECT CONVERT(nvarchar(4000),SERVERPROPERTY('InstanceDefaultBackupPath'))",token))??"";
        if(string.IsNullOrWhiteSpace(directory))throw new InvalidOperationException("Choose a backup directory accessible to the SQL Server service.");
        var result=new List<string>();
        foreach(string database in databases.Distinct(StringComparer.OrdinalIgnoreCase)){
            token.ThrowIfCancellationRequested();UserDatabase(database);
            string file=Path.Combine(directory,database+"_"+DateTime.Now.ToString("yyyyMMdd_HHmmss")+"_"+Guid.NewGuid().ToString("N")[..8]+".bak");
            log?.Report("Backing up "+database+" to "+file);
            using(var command=Command(connection,"BACKUP DATABASE "+Identifier(database)+" TO DISK=@file WITH COPY_ONLY,CHECKSUM,STATS=10")){command.Parameters.AddWithValue("@file",file);await command.ExecuteNonQueryAsync(token);}
            using(var verify=Command(connection,"RESTORE VERIFYONLY FROM DISK=@file")){verify.Parameters.AddWithValue("@file",file);await verify.ExecuteNonQueryAsync(token);}
            result.Add(file);log?.Report("Backup verified: "+database);
        }
        return result;
    }
    public static async Task<string> RestoreAsync(DatabaseOptions options,string file,string target,bool replace,string backupDirectory,IProgress<string>? log,CancellationToken token)
    {
        UserDatabase(target);if(string.IsNullOrWhiteSpace(file))throw new InvalidOperationException("Choose a .bak file.");
        await using var connection=options.Connection();await connection.OpenAsync(token);
        bool exists=await Scalar(connection,"SELECT DB_ID("+Literal(target)+")",token) is not (null or DBNull);
        if(exists&&!replace)throw new InvalidOperationException("The target database exists. Enable replacement explicitly or choose a new database name.");
        using(var verify=Command(connection,"RESTORE VERIFYONLY FROM DISK=@file")){verify.Parameters.AddWithValue("@file",file);await verify.ExecuteNonQueryAsync(token);}
        var files=new List<(string Logical,string Type)>();
        using(var query=Command(connection,"RESTORE FILELISTONLY FROM DISK=@file")){query.Parameters.AddWithValue("@file",file);using var reader=await query.ExecuteReaderAsync(token);while(await reader.ReadAsync(token))files.Add((Convert.ToString(reader["LogicalName"])!,Convert.ToString(reader["Type"])!));}
        if(files.Count==0||files.Any(f=>f.Type is not ("D" or "L")))throw new InvalidOperationException("This backup contains unsupported file types; use SQL Server tools to restore it.");
        string data=Convert.ToString(await Scalar(connection,"SELECT CONVERT(nvarchar(4000),SERVERPROPERTY('InstanceDefaultDataPath'))",token))??"";
        string logs=Convert.ToString(await Scalar(connection,"SELECT CONVERT(nvarchar(4000),SERVERPROPERTY('InstanceDefaultLogPath'))",token))??data;
        if(string.IsNullOrWhiteSpace(data))throw new InvalidOperationException("SQL Server's default data path is unavailable.");
        if(exists)await Backup(connection,new[]{target},backupDirectory,log,token);
        string suffix=Guid.NewGuid().ToString("N")[..8];
        string moves=string.Join(",",files.Select((f,i)=>"MOVE "+Literal(f.Logical)+" TO "+Literal(Path.Combine(f.Type=="L"?logs:data,target+"_"+suffix+"_"+i+(f.Type=="L"?".ldf":i==0?".mdf":".ndf")))));
        bool single=false;
        try{
            if(exists){using var exclusive=Command(connection,"ALTER DATABASE "+Identifier(target)+" SET SINGLE_USER WITH ROLLBACK IMMEDIATE");await exclusive.ExecuteNonQueryAsync(token);single=true;}
            using var restore=Command(connection,"RESTORE DATABASE "+Identifier(target)+" FROM DISK=@file WITH "+moves+",RECOVERY,STATS=10"+(exists?",REPLACE":""));restore.Parameters.AddWithValue("@file",file);
            log?.Report("Restoring "+target+"...");await restore.ExecuteNonQueryAsync(token);log?.Report("Restore completed: "+target);return target;
        }finally{
            if(single)try{using var multi=Command(connection,"ALTER DATABASE "+Identifier(target)+" SET MULTI_USER");await multi.ExecuteNonQueryAsync(CancellationToken.None);}catch(Exception error){log?.Report("Could not restore MULTI_USER: "+error.Message);}
        }
    }
    public static string CleanupSource()
    {
        var assembly=Assembly.GetExecutingAssembly();string resource=assembly.GetManifestResourceNames().Single(n=>n.EndsWith("Sql.CleanDatabase.sql",StringComparison.Ordinal));
        using var reader=new StreamReader(assembly.GetManifestResourceStream(resource)!);return reader.ReadToEnd();
    }
    public static List<CleanCommand> ParseCleanup(DatabaseOptions options,string source)
    {
        string cleaned=Regex.Replace(source,@"--[^\r\n]*","");cleaned=Regex.Replace(cleaned,@"(?im)^\s*GO\s*$","");
        var starts=Regex.Matches(cleaned,@"(?im)^[ \t]*(?:USE\s+\[|TRUNCATE\s+TABLE\b|DELETE\s+(?:FROM\s+)?\[|UPDATE\s+\[|INSERT\s+INTO\b|EXEC\s+\[|DBCC\s+CHECKIDENT\b)");
        var map=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase){{"SRO_vt_ACCOUNT",options.Account},{"SRO_vt_SHARD",options.Shard},{"Log_DB",options.Log}};
        string database="";var result=new List<CleanCommand>();
        for(int i=0;i<starts.Count;i++){
            string sql=cleaned[starts[i].Index..(i+1<starts.Count?starts[i+1].Index:cleaned.Length)].Trim();if(sql.Length==0)continue;
            var use=Regex.Match(sql,@"^USE\s+\[([^\]]+)\]",RegexOptions.IgnoreCase);
            if(use.Success){if(!map.TryGetValue(use.Groups[1].Value,out database!))throw new InvalidDataException("Unknown cleanup database.");UserDatabase(database);continue;}
            if(database.Length==0)throw new InvalidDataException("Cleanup statement has no database context.");
            string kind=Regex.Match(sql,@"^\w+").Value.ToUpperInvariant();
            var name=Regex.Match(sql,@"\[dbo\]\.\[([^\]]+)\]",RegexOptions.IgnoreCase);
            if(!name.Success&&kind=="DBCC")name=Regex.Match(sql,@"CHECKIDENT\s*\(\s*([A-Za-z0-9_]+)",RegexOptions.IgnoreCase);
            if(!name.Success)throw new InvalidDataException("Unrecognized cleanup object.");string obj=name.Groups[1].Value;Identifier(obj);
            if(kind=="EXEC"&&obj!="_TRAINING_CAMP_UPDATEHONORRANK")throw new InvalidDataException("Unexpected cleanup procedure.");
            if(kind=="TRUNCATE")sql="DELETE FROM [dbo]."+Identifier(obj);
            result.Add(new(database,obj,sql,kind));
        }
        if(result.Count<20)throw new InvalidDataException("The cleanup script is incomplete.");return result;
    }
    public static async Task<CleanupPlan> PlanCleanupAsync(DatabaseOptions options,CancellationToken token)
    {
        var commands=ParseCleanup(options,CleanupSource());var plan=new CleanupPlan();
        await using var connection=options.Connection();await connection.OpenAsync(token);
        foreach(string database in commands.Select(c=>c.Database).Distinct(StringComparer.OrdinalIgnoreCase)){
            var objects=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
            using(var query=Command(connection,"USE "+Identifier(database)+";SELECT o.name,o.type FROM sys.objects o JOIN sys.schemas s ON s.schema_id=o.schema_id WHERE s.name='dbo' AND o.type IN ('U','P')"))using(var reader=await query.ExecuteReaderAsync(token))while(await reader.ReadAsync(token))objects[reader.GetString(0)]=reader.GetString(1).Trim();
            var existing=commands.Where(c=>c.Database==database&&objects.ContainsKey(c.Object)).ToList();plan.Commands.AddRange(existing);
            plan.Skipped.AddRange(commands.Where(c=>c.Database==database&&!objects.ContainsKey(c.Object)).Select(c=>database+".dbo."+c.Object).Distinct());
            var cleared=existing.Where(c=>c.Kind is "TRUNCATE" or "DELETE").Select(c=>c.Object).ToHashSet(StringComparer.OrdinalIgnoreCase);
            var foreign=new List<(string Child,string Parent,string Name,bool Disabled,bool Trusted,string Schema)>();
            using(var query=Command(connection,"USE "+Identifier(database)+";SELECT ct.name,pt.name,f.name,f.is_disabled,f.is_not_trusted,SCHEMA_NAME(ct.schema_id) FROM sys.foreign_keys f JOIN sys.tables ct ON ct.object_id=f.parent_object_id JOIN sys.tables pt ON pt.object_id=f.referenced_object_id"))using(var reader=await query.ExecuteReaderAsync(token))while(await reader.ReadAsync(token))foreign.Add((reader.GetString(0),reader.GetString(1),reader.GetString(2),reader.GetBoolean(3),!reader.GetBoolean(4),reader.GetString(5)));
            bool changed;do{changed=false;foreach(var fk in foreign.Where(f=>cleared.Contains(f.Parent)&&!cleared.Contains(f.Child))){
                if(fk.Schema!="dbo"||fk.Child.StartsWith("_Ref",StringComparison.OrdinalIgnoreCase)||fk.Child.StartsWith("Tab_Ref",StringComparison.OrdinalIgnoreCase))throw new InvalidOperationException("Cleanup would affect a reference-table dependency: "+fk.Child);
                cleared.Add(fk.Child);plan.Dependencies.Add(new(database,fk.Child,"DELETE FROM [dbo]."+Identifier(fk.Child),"DEPENDENCY"));changed=true;
            }}while(changed);
            plan.Constraints.AddRange(foreign.Where(f=>cleared.Contains(f.Child)&&!f.Disabled).Select(f=>new ForeignKey(database,f.Schema,f.Child,f.Name,f.Trusted)));
            using(var query=Command(connection,"USE "+Identifier(database)+";SELECT OBJECT_NAME(object_id),seed_value,increment_value,last_value FROM sys.identity_columns WHERE OBJECT_SCHEMA_NAME(object_id)='dbo'"))using(var reader=await query.ExecuteReaderAsync(token))while(await reader.ReadAsync(token)){
                string table=reader.GetString(0);if(existing.Any(c=>c.Object.Equals(table,StringComparison.OrdinalIgnoreCase)&&c.Kind=="TRUNCATE"))plan.Identities.Add(new(database,table,Convert.ToDecimal(reader.GetValue(1),CultureInfo.InvariantCulture)-(reader.IsDBNull(3)?0:Convert.ToDecimal(reader.GetValue(2),CultureInfo.InvariantCulture))));
            }
        }
        return plan;
    }
    public static async Task CleanAsync(DatabaseOptions options,CleanupPlan plan,string backupDirectory,IProgress<string>? log,CancellationToken token)
    {
        if(plan.Commands.Count==0)throw new InvalidOperationException("Preview the cleanup plan first.");
        await using var connection=options.Connection();await connection.OpenAsync(token);
        await Backup(connection,plan.Databases,backupDirectory,log,token);
        using var transaction=connection.BeginTransaction();
        try{
            async Task Execute(string db,string sql){using var cmd=Command(connection,"USE "+Identifier(db)+";SET XACT_ABORT ON;"+sql,transaction);await cmd.ExecuteNonQueryAsync(token);}
            foreach(var fk in plan.Constraints)await Execute(fk.Database,"ALTER TABLE "+Identifier(fk.Schema)+"."+Identifier(fk.Table)+" NOCHECK CONSTRAINT "+Identifier(fk.Name));
            foreach(var item in plan.Dependencies.Concat(plan.Commands)){log?.Report(item.Kind+" "+item.Database+".dbo."+item.Object);await Execute(item.Database,item.Sql);}
            foreach(var identity in plan.Identities)await Execute(identity.Database,"DBCC CHECKIDENT ("+Literal("dbo."+identity.Table)+",RESEED,"+identity.Value.ToString(CultureInfo.InvariantCulture)+") WITH NO_INFOMSGS");
            foreach(var fk in plan.Constraints)await Execute(fk.Database,"ALTER TABLE "+Identifier(fk.Schema)+"."+Identifier(fk.Table)+(fk.Trusted?" WITH CHECK":"")+" CHECK CONSTRAINT "+Identifier(fk.Name));
            token.ThrowIfCancellationRequested();transaction.Commit();log?.Report("Cleanup committed. Reference data not named in the supplied script was retained.");
        }catch{try{transaction.Rollback();}catch{}throw;}
    }
}
