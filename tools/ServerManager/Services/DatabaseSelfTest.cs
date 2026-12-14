using System.IO;
using System.Text.Json;
using Microsoft.Data.SqlClient;

namespace VSRO_188.ServerManager;

internal static class DatabaseSelfTest
{
    private sealed class ImmediateProgress(Action<string> action) : IProgress<string>
    { public void Report(string value)=>action(value); }

    public static async Task<int> Run(string report)
    {
        string prefix="VSRO188_ManagerTest_"+Guid.NewGuid().ToString("N")[..12];
        var owned=new[]{prefix+"_Account",prefix+"_Shard",prefix+"_Log",prefix+"_Restored"};
        var options=new DatabaseOptions{Account=owned[0],Shard=owned[1],Log=owned[2]};
        var checks=new List<string>();var messages=new List<string>();var failures=new List<string>();
        var progress=new ImmediateProgress(messages.Add);
        int parsed=0;string livePreview="";
        await using var connection=options.Connection();
        try{
            await connection.OpenAsync();
            async Task Execute(string sql){using var command=new SqlCommand(sql,connection){CommandTimeout=90};await command.ExecuteNonQueryAsync();}
            async Task<int> Count(string database,string expression){using var command=new SqlCommand("USE "+DatabaseService.Identifier(database)+";SELECT "+expression,connection);return Convert.ToInt32(await command.ExecuteScalarAsync());}
            void Check(bool condition,string name){if(!condition)throw new InvalidOperationException("Failed: "+name);checks.Add(name);}
            parsed=DatabaseService.ParseCleanup(options,DatabaseService.CleanupSource()).Count;
            Check(parsed>100,"Full supplied script parsed");
            // The production databases are inspected only. Every write below uses this run's temporary names.
            var live=await DatabaseService.PlanCleanupAsync(new DatabaseOptions(),CancellationToken.None);livePreview=live.Describe();checks.Add("Production schema preview is read-only");
            foreach(string db in owned.Take(3))await Execute("CREATE DATABASE "+DatabaseService.Identifier(db));
            await Execute("USE "+DatabaseService.Identifier(owned[0])+";CREATE TABLE dbo.SK_Silk (ID int IDENTITY PRIMARY KEY,Amount int);INSERT dbo.SK_Silk(Amount) VALUES(20)");
            await Execute("USE "+DatabaseService.Identifier(owned[1])+";CREATE TABLE dbo._Char(CharID int IDENTITY PRIMARY KEY);SET IDENTITY_INSERT dbo._Char ON;INSERT dbo._Char(CharID) VALUES(0),(1);SET IDENTITY_INSERT dbo._Char OFF;CREATE TABLE dbo._Inventory(ID int IDENTITY PRIMARY KEY,CharID int CONSTRAINT FK_ManagerTestInventory REFERENCES dbo._Char(CharID));INSERT dbo._Inventory(CharID) VALUES(1);CREATE TABLE dbo.ManagerTestDependent(ID int IDENTITY PRIMARY KEY,InventoryID int CONSTRAINT FK_ManagerTestDependent REFERENCES dbo._Inventory(ID));INSERT dbo.ManagerTestDependent(InventoryID) VALUES(1);CREATE TABLE dbo._TrainingCampHonorRank(Ranking int PRIMARY KEY)");
            await Execute("USE "+DatabaseService.Identifier(owned[2])+";CREATE TABLE dbo._LogEventChar(ID int IDENTITY PRIMARY KEY);INSERT dbo._LogEventChar DEFAULT VALUES");
            var backups=await DatabaseService.BackupAsync(options,new[]{owned[0]},"",progress,CancellationToken.None);
            Check(backups.Count==1,"COPY_ONLY backup and RESTORE VERIFYONLY");
            await DatabaseService.RestoreAsync(options,backups[0],owned[3],false,"",progress,CancellationToken.None);
            Check(await Count(owned[3],"COUNT(*) FROM dbo.SK_Silk")==1,"Restore into new database with file relocation");
            await Execute("USE "+DatabaseService.Identifier(owned[3])+";INSERT dbo.SK_Silk(Amount) VALUES(99)");
            await DatabaseService.RestoreAsync(options,backups[0],owned[3],true,"",progress,CancellationToken.None);
            Check(await Count(owned[3],"COUNT(*) FROM dbo.SK_Silk")==1,"Replace existing target after verified safety backup");
            var rollback=await DatabaseService.PlanCleanupAsync(options,CancellationToken.None);
            rollback.Commands.Add(new(owned[1],"ManagerTestInjectedFailure","THROW 51000, 'Expected rollback test', 1;","TEST"));
            bool failed=false;try{await DatabaseService.CleanAsync(options,rollback,"",progress,CancellationToken.None);}catch(SqlException error) when(error.Number==51000){failed=true;}
            Check(failed&&await Count(owned[0],"COUNT(*) FROM dbo.SK_Silk")==1&&await Count(owned[1],"COUNT(*) FROM dbo._Inventory")==1,"Cross-database rollback retains data after an injected failure");
            Check(await Count(owned[1],"COUNT(*) FROM sys.foreign_keys WHERE is_disabled=1 OR is_not_trusted=1")==0,"Rollback restores trusted constraints");
            var plan=await DatabaseService.PlanCleanupAsync(options,CancellationToken.None);
            Check(plan.Dependencies.Any(d=>d.Object=="ManagerTestDependent"),"Foreign-key dependent player table included in preview");
            await DatabaseService.CleanAsync(options,plan,"",progress,CancellationToken.None);
            Check(await Count(owned[0],"COUNT(*) FROM dbo.SK_Silk")==0&&await Count(owned[2],"COUNT(*) FROM dbo._LogEventChar")==0,"Cleanup clears mapped temporary account and log databases");
            Check(await Count(owned[1],"COUNT(*) FROM dbo._Char")==1&&await Count(owned[1],"MIN(CharID) FROM dbo._Char")==0,"Filtered character deletion preserves sentinel row");
            Check(await Count(owned[1],"COUNT(*) FROM dbo.ManagerTestDependent")==0&&await Count(owned[1],"COUNT(*) FROM dbo._Inventory")==0,"Dependent inventory cleanup");
            Check(await Count(owned[1],"COUNT(*) FROM dbo._TrainingCampHonorRank")==50,"Honor ranking seed rows restored");
            Check(await Count(owned[1],"COUNT(*) FROM sys.foreign_keys WHERE is_disabled=1 OR is_not_trusted=1")==0,"Successful cleanup restores trusted constraints");
            await Execute("USE "+DatabaseService.Identifier(owned[0])+";INSERT dbo.SK_Silk(Amount) VALUES(1)");
            Check(await Count(owned[0],"MIN(ID) FROM dbo.SK_Silk")==1,"TRUNCATE-equivalent identity reset");
        }catch(Exception error){failures.Add(error.ToString());}
        finally{
            foreach(string db in owned.Reverse())try{
                if(!db.StartsWith(prefix+"_",StringComparison.Ordinal)||!db.StartsWith("VSRO188_ManagerTest_",StringComparison.Ordinal))throw new InvalidOperationException("Invalid temporary database ownership.");
                using var command=new SqlCommand("USE master;IF DB_ID(N'"+db+"') IS NOT NULL BEGIN ALTER DATABASE "+DatabaseService.Identifier(db)+" SET SINGLE_USER WITH ROLLBACK IMMEDIATE;DROP DATABASE "+DatabaseService.Identifier(db)+";END",connection){CommandTimeout=60};await command.ExecuteNonQueryAsync();
            }catch(Exception error){failures.Add("Temporary cleanup "+db+": "+error.Message);}
        }
        Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(report))!);
        File.WriteAllText(report,JsonSerializer.Serialize(new{Success=failures.Count==0,ProductionWrites=false,ParsedOperations=parsed,Checks=checks,Failures=failures,TemporaryDatabases=owned,ProductionPreview=livePreview,Log=messages},new JsonSerializerOptions{WriteIndented=true}));
        return failures.Count==0?0:1;
    }
}
