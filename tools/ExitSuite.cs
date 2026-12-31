// Self-contained upgrade test. The harness is started on the QA desktop.
// Both executables use test-only settings directories and the bundled silent film.
using System;
using System.IO;
using System.Diagnostics;
using System.Threading;

class ExitSuite {
    static string root=Path.Combine(Environment.CurrentDirectory,"build-qa");
    static string log=Path.Combine(root,"exit-suite.log");
    static void Check(bool ok,string name) {
        File.AppendAllText(log,(ok?"PASS ":"FAIL ")+name+Environment.NewLine);
        if(!ok) throw new InvalidOperationException(name);
    }
    static Process Launch(string exe){
        var info=new ProcessStartInfo(exe){UseShellExecute=false,WorkingDirectory=Environment.CurrentDirectory};
        info.EnvironmentVariables["LITTER_TEST_EXIT"]="1";
        var p=Process.Start(info);
        var watch=Stopwatch.StartNew();
        while(!p.HasExited && watch.ElapsedMilliseconds<12000){
            p.Refresh();
            if (p.MainWindowHandle!=IntPtr.Zero && File.Exists(Path.Combine(Path.GetDirectoryName(exe),"test-config","ready"))) break;
            Thread.Sleep(80);
        }
        return p;
    }
    static string Prepare(string name){
        string dir=Path.Combine(root,"upgrade-test",name);
        Directory.CreateDirectory(Path.Combine(dir,"test-config","LitterPlayer"));
        foreach(string file in new string[]{"LitterPlayer.exe","libmpv-2.dll","Sundown.mp4"})
            File.Copy(Path.Combine(root,file),Path.Combine(dir,file),true);
        File.Delete(Path.Combine(dir,"test-config","ready"));
        File.WriteAllText(Path.Combine(dir,"test-config","LitterPlayer","LitterPlayer.ini"),"[General]\r\nvolume=31\r\nexisting=keep\r\n");
        return Path.Combine(dir,"LitterPlayer.exe");
    }
    public static int Main(){
        File.WriteAllText(log,"");
        var installed=Prepare("installed");
        var portable=Prepare("portable");
        try {
            using(var first=Launch(installed))using(var second=Launch(portable)){
                Check(PlayerExit.Running(installed)&&PlayerExit.Running(portable),"two copies launched");
                first.Refresh();
                File.AppendAllText(log,"start pid="+first.Id+" window="+first.MainWindowHandle+" title="+first.MainWindowTitle+" responds="+first.Responding+Environment.NewLine);
                var finished=PlayerExit.CloseAndWait(installed,12000);
                first.Refresh();
                File.AppendAllText(log,"close="+finished+" exited="+first.HasExited+" window="+(first.HasExited?first.ExitCode.ToString():first.MainWindowTitle)+Environment.NewLine);
                Check(finished && first.WaitForExit(1000)&&first.ExitCode==0,"normal close of update target");
                Check(!second.HasExited,"other copy remains open");
                var config=File.ReadAllText(Path.Combine(Path.GetDirectoryName(installed),"test-config","LitterPlayer","LitterPlayer.ini"));
                Check(config.Contains("volume=57")&&config.Contains("existing=keep"),"player saved settings without losing old options");
                Check(PlayerExit.CloseAndWait(installed,800),"update when already closed");
                Check(PlayerExit.CloseAndWait(portable,12000)&&second.WaitForExit(1000),"test copy cleanup");
            }
            return 0;
        }catch(Exception e){
            File.AppendAllText(log,e.ToString());
            return 4;
        }
    }
}
