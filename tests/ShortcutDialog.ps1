param([Parameter(Mandatory)][string]$Portable)
$ErrorActionPreference = 'Stop'
if ($env:RUNNER_ENVIRONMENT -ne 'github-hosted' -or !(Test-Path "$Portable\portable") -or (Test-Path "$Portable\Ditto.Settings")) {
    throw 'Use a clean portable directory on a hosted Windows runner.'
}

# Exercise the packaged MFC controls with their Win32 messages. Restrict all
# window lookups to the fresh process and never send input to the desktop.
Add-Type @'
using System;
using System.Runtime.InteropServices;
using System.Threading;
public static class DialogTest {
    [DllImport("user32.dll")] static extern IntPtr FindWindowEx(IntPtr parent, IntPtr after, string cls, string title);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out uint process);
    [DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr window, int id);
    [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr window);
    [DllImport("user32.dll")] static extern IntPtr GetLastActivePopup(IntPtr window);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr window, int msg, int w, int l);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr SendMessage(IntPtr window, int msg, int w, string text);
    [DllImport("user32.dll")] static extern IntPtr SendMessageTimeout(IntPtr window, int msg, int w, int l, int flags, int ms, out IntPtr result);
    static IntPtr Find(uint pid, string cls, int control = 0) {
        for (int i=0; i<100; i++) {
            IntPtr window = IntPtr.Zero;
            while ((window = FindWindowEx(IntPtr.Zero, window, cls, null)) != IntPtr.Zero) {
                uint owner;
                GetWindowThreadProcessId(window, out owner);
                if (owner != pid) continue;
                if (control == 0xFFFF) {
                    if (GetDlgItem(window,1) != IntPtr.Zero && GetDlgItem(window,0x3020) == IntPtr.Zero)
                        return window;
                } else if (control == 0 || GetDlgItem(window, control) != IntPtr.Zero) return window;
            }
            if (i==95) Console.WriteLine("Still waiting for " + cls + " with control " + control);
            Thread.Sleep(100);
        }
        throw new Exception("Missing window " + cls + " control " + control);
    }
    static IntPtr Control(IntPtr parent, int id) {
        IntPtr control = GetDlgItem(parent, id);
        if (control == IntPtr.Zero) throw new Exception("Missing control " + id);
        return control;
    }
    static IntPtr Send(IntPtr window, int msg, int w = 0) {
        IntPtr result;
        if (SendMessageTimeout(window,msg,w,0,2,5000,out result) == IntPtr.Zero)
            throw new Exception("Timeout sending " + msg);
        return result;
    }
    static void Check(bool pass, string name) {
        if (!pass) throw new Exception(name);
        Console.WriteLine("PASS " + name);
    }
    static void Click(IntPtr page, int button) {
        Send(Control(page,button),0xf5);
    }
    public static void Run(uint pid) {
        IntPtr main = Find(pid,"Ditto");
        Console.WriteLine("PASS portable started");
        Thread.Sleep(1000);
        PostMessage(main,1024+220,0,0);
        IntPtr sheet = Find(pid,"#32770",0x3020);
        Send(sheet,1024+101,4); // PSM_SETCURSEL
        IntPtr page = Send(sheet,1024+118); // PSM_GETCURRENTPAGEHWND
        IntPtr filter = Control(page,2176), list = Control(page,1014);
        IntPtr combo = Control(page,2131), key = Control(page,2024);
        Check((int)Send(list,0x1004)>30,"command list populated");
        SendMessage(filter,12,0,"no-such-shortcut");
        Check((int)Send(list,0x1004)==0 && !IsWindowEnabled(Control(page,1040)),"empty results disable assignment");
        SendMessage(filter,12,0,"查看完整说明");
        Check((int)Send(list,0x1004)==1,"localized command search");
        SendMessage(filter,12,0,"ctrl+1");
        Check((int)Send(list,0x1004)==1 && (int)Send(combo,0x146)==2,"compact shortcut search");
        Click(page,2124);
        Check((int)Send(combo,0x146)==1 && (int)Send(key,1024+2)%256==0x61,"removing the first binding selects numpad 1");
        Click(page,2132);
        Check((int)Send(combo,0x146)==2 && !IsWindowEnabled(Control(page,2132)),"only one draft slot");
        Send(key,1024+1,0x72); // F3 belongs to Show Description, hidden by the filter
        Check((int)Send(key,1024+2)==0x72, "F3 recorded");
        var assignment = System.Threading.Tasks.Task.Run(() => Click(page,1040));
        Thread.Sleep(650);
        IntPtr warning = GetLastActivePopup(sheet);
        Console.WriteLine("Sheet {0}, popup {1}, sheet active {2}, page active {3}, completed {4}",sheet,warning,IsWindowEnabled(sheet),IsWindowEnabled(page),assignment.IsCompleted);
        if (warning==sheet || warning==IntPtr.Zero) warning = Find(pid,"#32770",0xFFFF);
        Check(warning!=sheet && (!IsWindowEnabled(page) || !IsWindowEnabled(sheet)),"reject conflicts with filtered-out actions");
        Click(warning,1);
        assignment.Wait();
        Send(key,1024+1,0x78);
        Click(page,2146);
        IntPtr second = Control(page,2025);
        Send(second,1024+1,0x79);
        Click(page,1040);
        Click(page,2146);
        Click(page,2146);
        Check((int)Send(second,1024+2)==0x79,"toggling second stroke preserves F10");
        SendMessage(filter,12,0,"F9 - F10");
        Check((int)Send(list,0x1004)==1,"search for assigned sequence");
        Click(page,2177);
        Check((int)Send(key,1024+2)==0x231 && (int)Send(combo,0x146)==2,"restore selected command");
        SendMessage(filter,12,0,"F3");
        Send(key,1024+1,0x78);
        Click(page,1040);
        Click(sheet,1);
    }
}
'@
@('[Ditto]', 'LanguageFile=Chinese Simplified', 'ShowStartupMessage=0') |
    Set-Content "$Portable\Ditto.Settings" -Encoding Unicode
$app = Start-Process "$Portable\Ditto.exe" -WorkingDirectory $Portable -WindowStyle Hidden -PassThru
try {
    [DialogTest]::Run($app.Id)
    Start-Sleep -Milliseconds 600
    if ($app.HasExited -or !(Select-String -Path "$Portable\Ditto.Settings" -Pattern '^QP_ShortCut_1_0_A=120$' -Quiet)) {
        throw 'F9 was not persisted to the portable profile'
    }
    Write-Host 'PASS portable settings persisted'
} finally {
    if (!$app.HasExited) { Stop-Process -Id $app.Id }
}
