$ErrorActionPreference = 'Stop'
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class DemoProbe {
    [DllImport("user32.dll")] public static extern IntPtr FindWindowEx(IntPtr parent, IntPtr after, string cls, string title);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, int msg, int w, int l);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out Rect r);
    [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h,int x,int y,int w,int height,bool redraw);
    [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
    [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h,IntPtr dc);
    [DllImport("gdi32.dll")] static extern uint GetPixel(IntPtr dc,int x,int y);
    public struct Rect {public int left,top,right,bottom;}
    public static int Point(IntPtr h, int dy) {
        Rect r;
        if(!GetClientRect(h,out r)) throw new Exception("GetClientRect");
        return ((r.bottom/2+dy)<<16) | (r.right/2);
    }
    public static uint Accent(IntPtr h) {
        int p = Point(h,-119);
        var dc=GetDC(h);
        try { return GetPixel(dc,p&65535,p>>16); }
        finally { ReleaseDC(h,dc); }
    }
}
'@
$p = Start-Process "$PSScriptRoot\BloodImGui.exe" -PassThru
function ExpectColor($color) {
    for ($i=0; $i -lt 60; $i++) {
        Start-Sleep -Milliseconds 50
        $actual = [DemoProbe]::Accent($h)
        if ($actual -eq $color) { "OK: {0:X6}" -f $actual; return }
    }
    throw ("Expected {0:X6}, got {1:X6}" -f $color,$actual)
}
function SendEvent($msg,$key,$data) {
    if (![DemoProbe]::PostMessage($h,$msg,$key,$data)) { throw 'PostMessage failed' }
}
try {
    $h = [IntPtr]::Zero
    for ($i=0; $i -lt 60; $i++) {
        Start-Sleep -Milliseconds 50
        $h = [DemoProbe]::FindWindowEx([IntPtr]::Zero,$h,'BloodImGui010','BloodImGui 0.1.0')
        [uint32]$owner = 0
        if ($h -ne [IntPtr]::Zero) {
            $null = [DemoProbe]::GetWindowThreadProcessId($h,[ref]$owner)
            if ($owner -eq $p.Id) { break }
        }
    }
    if ($owner -ne $p.Id) { throw 'Demo window not found' }
    ExpectColor 0x7c64ff
    SendEvent 256 32 0
    ExpectColor 0xbfdf61
    if (![DemoProbe]::MoveWindow($h,60,60,560,380,$true)) { throw 'Resize failed' }
    ExpectColor 0xbfdf61
    $point = [DemoProbe]::Point($h,65)
    SendEvent 513 1 $point
    SendEvent 514 0 $point
    ExpectColor 0x7c64ff
    SendEvent 256 27 0
    if (!$p.WaitForExit(3000) -or $p.ExitCode -ne 0) { throw 'Exit failed' }
    'OK: Esc'
} finally {
    if (!$p.HasExited) { $null = $p.CloseMainWindow() }
}
