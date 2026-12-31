using System;
using System.Diagnostics;
using System.IO;
using System.Threading;
using System.ComponentModel;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

// Only the copy being replaced, in this session, may receive WM_CLOSE.
internal static class PlayerExit {
    static readonly int Session = CurrentSession();
    static int CurrentSession() { using (var p=Process.GetCurrentProcess())return p.SessionId; }

    static bool Matches(Process p,string executable) {
        try {
            return !p.HasExited && p.SessionId==Session &&
                string.Equals(Path.GetFullPath(p.MainModule.FileName),
                              Path.GetFullPath(executable), StringComparison.OrdinalIgnoreCase);
        } catch (InvalidOperationException) {return false;}
          catch (Win32Exception) {return false;}
    }
    public static bool Running(string executable) {
        if (!File.Exists(executable))return false;
        bool found=false;
        foreach (var p in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(executable))) {
            using(p){found |= Matches(p,executable);}
        }
        return found;
    }
    delegate bool WindowCallback(IntPtr handle,IntPtr data);
    [DllImport("user32.dll")]static extern bool EnumWindows(WindowCallback visit,IntPtr data);
    [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr window,out uint pid);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern int GetWindowText(IntPtr h,StringBuilder text,int count);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern int GetClassName(IntPtr h,StringBuilder text,int count);
    [DllImport("user32.dll",SetLastError=true)]static extern bool PostMessage(IntPtr h,uint msg,IntPtr w,IntPtr l);
    static bool RequestExit(Process p) {
        try {
            using(var signal=EventWaitHandle.OpenExisting(@"Local\LitterPlayer.Update.Exit."+p.Id)) {
                return signal.Set();
            }
        }catch(WaitHandleCannotBeOpenedException){}
         catch(UnauthorizedAccessException){}
        // Alpha 5 and earlier can expose multiple top-level helper windows.
        // Prefer the actual Qt player window over Process.MainWindowHandle.
        bool notified=false;
        var label=new StringBuilder(1024);
        var cls=new StringBuilder(256);
        EnumWindows(delegate(IntPtr h, IntPtr unused) {
            uint pid;GetWindowThreadProcessId(h,out pid);
            if(pid!=(uint)p.Id)return true;
            GetWindowText(h,label,label.Capacity);
            GetClassName(h,cls,cls.Capacity);
            if(!cls.ToString().StartsWith("Qt",StringComparison.Ordinal) ||
               !label.ToString().EndsWith("LitterPlayer",StringComparison.OrdinalIgnoreCase))return true;
            if(PostMessage(h,0x0010,IntPtr.Zero,IntPtr.Zero))notified=true;
            return true;
        },IntPtr.Zero);
        return notified || p.CloseMainWindow();
    }
    public static bool CloseAndWait(string executable, int timeoutMs) {
        if (!File.Exists(executable))return true;
        var clock=Stopwatch.StartNew();
        var requested=new HashSet<int>();
        do {
            bool pending=false;
            foreach(var p in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(executable))) {
                using(p) {
                    if(!Matches(p,executable))continue;
                    try {
                        // Refresh until a window exists (the player may still be starting).
                        if(!requested.Contains(p.Id) && RequestExit(p))requested.Add(p.Id);
                        pending |= !p.HasExited;
                    } catch(InvalidOperationException) {}
                      catch(Win32Exception) {pending=true;}
                }
            }
            if(!pending)return true;
            Thread.Sleep(120);
        } while(clock.ElapsedMilliseconds < timeoutMs);
        return !Running(executable);
    }
}
