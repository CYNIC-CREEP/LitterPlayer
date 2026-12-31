# Read-only Shell check. Registry keys alone do not prove the app is offered.
$ErrorActionPreference='Stop'
if (!('VideoAssociations' -as [type])) {
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
[ComImport, InterfaceType(ComInterfaceType.InterfaceIsIUnknown), Guid("F04061AC-1659-4a3f-A954-775AA57FC083")]
interface IPlayerHandler {
    [PreserveSig] int GetName([MarshalAs(UnmanagedType.LPWStr)]out string path);
    [PreserveSig] int GetUIName([MarshalAs(UnmanagedType.LPWStr)]out string name);
}
[ComImport, InterfaceType(ComInterfaceType.InterfaceIsIUnknown), Guid("973810ae-9599-4b88-9e4d-6ee98c9552da")]
interface IPlayerHandlerEnumerator {
    [PreserveSig] int Next(uint count, [MarshalAs(UnmanagedType.Interface)]out IPlayerHandler handler, out uint fetched);
}
public static class VideoAssociations {
    [DllImport("shell32.dll",CharSet=CharSet.Unicode,ExactSpelling=true)]
    static extern int SHAssocEnumHandlers(string extension,int filter,out IPlayerHandlerEnumerator handlers);
    public static bool HasPlayer(string ext){
        IPlayerHandlerEnumerator entries;
        if(SHAssocEnumHandlers(ext,0,out entries)!=0 || entries==null) return false;
        IPlayerHandler app;
        uint got;
        try{
            while(entries.Next(1,out app,out got)==0 && got==1){
                string name,path;
                try{
                    app.GetUIName(out name);
                    app.GetName(out path);
                    if(String.Equals(name,"LitterPlayer",StringComparison.OrdinalIgnoreCase) ||
                       (path!=null && path.EndsWith("\\LitterPlayer.exe",StringComparison.OrdinalIgnoreCase))) return true;
                }finally{ Marshal.ReleaseComObject(app); }
            }
        }finally{ Marshal.ReleaseComObject(entries); }
        return false;
    }
}
'@
}
Get-Content "$PSScriptRoot/../src/formats.txt" | ForEach-Object{
    [PSCustomObject]@{Format=".$_";Listed=[VideoAssociations]::HasPlayer(".$_")}
}
