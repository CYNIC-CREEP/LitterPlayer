param([switch]$ExitTest)
# Run only the integration test executable on an isolated Win32 desktop so a
# fullscreen test cannot interrupt the foreground app. Never switch desktops.
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
if(!$env:QT_ROOT){$env:QT_ROOT="$pwd\.tools"}
$env:PATH="$env:QT_ROOT\bin;$env:PATH"
$env:QML_IMPORT_PATH="$env:QT_ROOT\qml"
$env:QT_PLUGIN_PATH="$env:QT_ROOT\plugins"
if(!('LitterUITest' -as [type])){
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.ComponentModel;
public static class LitterUITest {
    [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
    struct STARTUPINFO {
        public int size;
        public string reserved,desktop,title;
        public int x,y,width,height,columns,rows,fill,flags;
        public short show,count;
        public IntPtr bytes,input,output,error;
    }
    [StructLayout(LayoutKind.Sequential)]
    struct PROCESS_INFORMATION {public IntPtr process,thread;public int pid,tid;}
    [DllImport("user32.dll",SetLastError=true, CharSet=CharSet.Unicode)]
    static extern IntPtr CreateDesktop(string name,IntPtr device,IntPtr mode,int flags,uint access,IntPtr security);
    [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr handle);
    [DllImport("kernel32.dll",SetLastError=true,CharSet=CharSet.Unicode)]
    static extern bool CreateProcess(string file,string command,IntPtr ps,IntPtr ts,bool inherit,int flags,IntPtr env,string dir,ref STARTUPINFO info,out PROCESS_INFORMATION child);
    [DllImport("kernel32.dll")]static extern bool CloseHandle(IntPtr handle);
    [DllImport("kernel32.dll")]static extern uint WaitForSingleObject(IntPtr handle,uint ms);
    [DllImport("kernel32.dll")]static extern bool GetExitCodeProcess(IntPtr handle,out int code);
    public static int Run(string work,bool exitTest) {
        string desktop="LitterPlayerQA_"+Guid.NewGuid().ToString("N");
        IntPtr handle=CreateDesktop(desktop,IntPtr.Zero,IntPtr.Zero,0,0x00cf,IntPtr.Zero);
        if(handle==IntPtr.Zero)throw new Win32Exception();
        try {
            STARTUPINFO si=new STARTUPINFO();
            si.size=Marshal.SizeOf(si);
            si.desktop=desktop;
            PROCESS_INFORMATION child;
            var file=Path.Combine(work,exitTest?@"build-qa\ExitSuite.exe":@"build-qa\LitterPlayer.exe");
            var command=Environment.GetEnvironmentVariable("LITTER_RESTART_CASE")=="explicit"
                ? "\""+file+"\" \""+Path.Combine(work,@"build-qa\queue\片段 10.mp4")+"\"" : null;
            if(Environment.GetEnvironmentVariable("LITTER_PRESENT_PROBE")=="motion")
                command="\""+file+"\" \""+Path.Combine(work,@"build-qa\motion-fixture\bar.mp4")+"\"";
            if(!CreateProcess(file,command,IntPtr.Zero,IntPtr.Zero,false,0,IntPtr.Zero,work,ref si,out child))
                throw new Win32Exception();
            CloseHandle(child.thread);
            try {
                if(WaitForSingleObject(child.process,100000)!=0)throw new TimeoutException();
                int result;GetExitCodeProcess(child.process,out result);return result;
            }finally{CloseHandle(child.process);}
        }finally{CloseDesktop(handle);}
    }
}
'@
}
if(!$ExitTest){Set-Content build-qa/qa.log -Value ''}
$rc=[LitterUITest]::Run($pwd.Path,$ExitTest.IsPresent)
if(!$ExitTest){Get-Content build-qa/qa.log -Encoding UTF8}
if($rc){throw "Integration test exited $rc"}
