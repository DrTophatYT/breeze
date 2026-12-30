# Runs Breeze.exe on a real Windows desktop: screenshots, memory, CPU, and that the taskbar comes back.
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force out | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices; using System.Text; using System.Collections.Generic;
public static class W {
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] public static extern int GetWindowLong(IntPtr h, int i);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] public static extern uint GetGuiResources(IntPtr p, uint f);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte sc, uint f, UIntPtr e);
  [DllImport("user32.dll")] public static extern IntPtr WindowFromPoint(P p);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int t, bool r);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern bool SystemParametersInfo(uint a, uint b, string p, uint f);
  [DllImport("user32.dll", EntryPoint="SystemParametersInfoW")] public static extern bool SetFlag(uint a, uint b, IntPtr p, uint f);
  public delegate bool Each(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(Each e, IntPtr l);
  public static string Cls(IntPtr h) { var s = new StringBuilder(64); GetClassName(h, s, 64); return s.ToString(); }
  public static List<IntPtr> Visible(string cls) { var o = new List<IntPtr>(); EnumWindows((h, l) => { if (IsWindowVisible(h) && Cls(h) == cls) o.Add(h); return true; }, IntPtr.Zero); return o; }
  public struct P { public int x, y; }
  public struct R { public int l, t, r, b; }
}
'@
[W]::SetProcessDPIAware() | Out-Null
$script:n = 0; $script:bad = 0
function Say($t) { Write-Host $t; Add-Content out/log.txt $t }
function Check($ok, $t) { if ($ok) { Say "ok    $t" } else { Say "FAIL  $t"; $script:bad++ } }
function Shot($name) {
  $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
  $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  $g = [System.Drawing.Graphics]::FromImage($i)
  try { $g.CopyFromScreen($b.X, $b.Y, 0, 0, $i.Size); $script:n++; $i.Save("$pwd\out\{0:d2}-$name.png" -f $script:n) } catch { Say "no screenshot: $_" }
  $g.Dispose(); $i.Dispose()
}
function Rect($h) { $r = New-Object W+R; [W]::GetWindowRect($h, [ref]$r) | Out-Null; $r }
function Click($x, $y) { [W]::SetCursorPos($x, $y) | Out-Null; Start-Sleep -m 150; [W]::mouse_event(2,0,0,0,[UIntPtr]::Zero); Start-Sleep -m 40; [W]::mouse_event(4,0,0,0,[UIntPtr]::Zero) }
function Use($p) { $p.Refresh(); "{0:n1} MB private, {1:n1} MB working set, {2} handles, {3} GDI, {4} USER" -f ($p.PrivateMemorySize64/1MB), ($p.WorkingSet64/1MB), $p.HandleCount, [W]::GetGuiResources($p.Handle,0), [W]::GetGuiResources($p.Handle,1) }


function Find($c) { [W]::FindWindow($c, [NullString]::Value) }
function Front { [W]::GetForegroundWindow() }
function Key($vk, $up) { [W]::keybd_event($vk, 0, $(if ($up) { 2 } else { 0 }), [UIntPtr]::Zero) }
function Pixel($x, $y) { $i = New-Object System.Drawing.Bitmap 1, 1; $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen($x, $y, 0, 0, $i.Size); $c = $i.GetPixel(0, 0); $g.Dispose(); $i.Dispose(); $c }
function Light($c) { [int](.3 * $c.R + .59 * $c.G + .11 * $c.B) }
function Under($x, $y) { $p = New-Object W+P; $p.x = $x; $p.y = $y; [W]::Cls([W]::WindowFromPoint($p)) }
function Burst($name, $count, $gap, $bx = 0, $by = 0, $bw = 0, $bh = 0) {  # keeps frames in memory first, so saving does not slow the capture down
  if (-not $bw) { $bw = $scr.Width; $bh = $SH }; $f = @()
  for ($k = 0; $k -lt $count; $k++) { $i = New-Object System.Drawing.Bitmap $bw, $bh; $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen($bx, $by, 0, 0, $i.Size); $g.Dispose(); $f += $i; Start-Sleep -m $gap }
  $script:n++; $k = 0; foreach ($i in $f) { $i.Save(("$pwd\out\{0:d2}-$name-{1:d2}.png" -f $script:n, $k)); $i.Dispose(); $k++ }
}
$iniPath = "$env:LOCALAPPDATA\Breeze\breeze.ini"
$note = "$env:WINDIR\System32\notepad.exe"
function Settings($h) {
  New-Item -ItemType Directory -Force (Split-Path $iniPath) | Out-Null
  $t = "[valg]`r`n"; foreach ($k in $h.Keys) { $t += "$k=$($h[$k])`r`n" }
  $t += "[festet]`r`nantall=1`r`nn0=$note`r`ns0=$note`r`n"
  [IO.File]::WriteAllText($iniPath, $t, [Text.Encoding]::Unicode)
}
function Begin { $script:b = Start-Process ./Breeze.exe -PassThru; $null = $b.Handle; Start-Sleep 3; $script:dock = Find 'Breeze'; Check (-not $b.HasExited -and [W]::IsWindowVisible($dock)) 'Breeze starts and the dock is visible' }
function Finish {
  [W]::PostMessage($dock, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null
  Check ($b.WaitForExit(5000) -and $b.ExitCode -eq 0) 'quits when asked, without an error'; Start-Sleep 1
  Check ([W]::IsWindowVisible($tray)) 'the Windows taskbar is back'
}
# Middle of icon number $i in the dock. 0 is Start, 1 is Notepad, which is pinned first.
$script:pad = 268  # room for magnified icons at both ends. 92 when Magnification is off
function IconX($i) { $r = Rect (Find 'BreezeIkoner'); $n = [math]::Round(($r.r - $r.l - $pad) / 46); [int](($r.l + $r.r) / 2 + 46 * ($i + .5 - $n / 2)) }
function Idle($what) { [W]::SetCursorPos(500, 300) | Out-Null; Start-Sleep 2; $b.Refresh(); $c0 = $b.TotalProcessorTime.TotalMilliseconds; Start-Sleep 8; $b.Refresh(); $c = $b.TotalProcessorTime.TotalMilliseconds - $c0; Say "$what`: $(Use $b), $c ms CPU in 8 s"; Check ($c -lt 60) "$what`: almost no CPU at rest" }
$calm = @{ forstorring = 1; genie = 1; previews = 1; wallpaper = 1; edge = 1; reflection = 1; rolling = 1; glass = 0 }
function Notes { @([W]::Visible('Notepad')) }

$pk = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
if (-not (Test-Path $pk)) { New-Item -Force $pk | Out-Null }
# Without a graphics card Windows draws glass as a solid color. This makes it draw the real thing, so it can be tested.
Set-ItemProperty $pk EnableTransparency 1; New-ItemProperty HKLM:\SOFTWARE\Microsoft\Windows\Dwm ForceEffectMode -Value 2 -PropertyType DWord -Force | Out-Null; Stop-Process -Name dwm -Force; Start-Sleep 5
try { Set-DisplayResolution -Width 1600 -Height 900 -Force | Out-Null } catch { Say "resolution: $_" }
Start-Sleep 2
Set-ItemProperty $pk SystemUsesLightTheme 0; Set-ItemProperty $pk AppsUseLightTheme 0
[W]::SetFlag(0x1043, 0, [IntPtr]1, 3) | Out-Null  # animations on, as on an ordinary PC
Start-Sleep 2
$scr = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $SH = $scr.Height; $barY = $SH - 24
Say ("Windows " + [Environment]::OSVersion.Version + ", screen $($scr.Width)x$SH")
$tray = Find 'Shell_TrayWnd'
foreach ($c in 'CASCADIA_HOSTING_WINDOW_CLASS', 'ConsoleWindowClass') { foreach ($h in [W]::Visible($c)) { [W]::ShowWindow($h, 6) | Out-Null } }

if ($env:PART -eq 'calm') {
Say '--- the calm add-ons on'
Settings $calm
Start-Process notepad; Start-Sleep 2; Start-Process explorer 'C:\Windows'; Start-Sleep 4
$n1 = (Notes)[0]; [W]::MoveWindow($n1, 120, 90, 700, 420, $true) | Out-Null
Begin
Shot 'dock'
[W]::SetCursorPos((IconX 1), $barY) | Out-Null; Start-Sleep -m 1200
$card = [W]::Visible('BreezeKort')
Check ($card.Count -eq 1) 'a live preview shows when the pointer rests on Notepad'
Shot 'preview'
if ($card.Count) {
  $r = Rect $card[0]; Say "preview card: $($r.l),$($r.t) $($r.r - $r.l)x$($r.b - $r.t)"
  $ex = [W]::Visible('CabinetWClass'); if ($ex.Count) { [W]::SetForegroundWindow($ex[0]) | Out-Null; Start-Sleep -m 500 }
  for ($y = $barY; $y -gt ($r.t + $r.b) / 2; $y -= 6) { [W]::SetCursorPos((IconX 1), $y) | Out-Null; Start-Sleep -m 10 }
  Start-Sleep -m 500; Check ([W]::IsWindowVisible($card[0])) 'the preview stays while the pointer is on it'; Shot 'preview-pointer'
  Click ([int](($r.l + $r.r) / 2)) ([int](($r.t + $r.b) / 2)); Start-Sleep -m 700
  Check ((Front) -eq $n1) 'clicking the preview brings Notepad forward'
  Check ([W]::Visible('BreezeKort').Count -eq 0) 'the preview closes'
}
# Pointer quickly across the whole bar
$r = Rect $dock; for ($x = 100; $x -lt $r.r - 60; $x += 10) { [W]::SetCursorPos($x, $barY) | Out-Null; Start-Sleep -m 5 }
[W]::SetCursorPos(400, $barY) | Out-Null; Start-Sleep -m 500; Shot 'edge-light'
$edge = Light (Pixel 400 ($SH - 48)); $off = Light (Pixel 900 ($SH - 48)); Say "edge light: $edge under the pointer, $off away from it"; Check ($edge -gt $off + 40) 'the edge light follows the pointer'
[W]::SetCursorPos(500, 300) | Out-Null; Start-Sleep 1
# Wallpaper
$q0 = Pixel 200 ($SH - 20)
$i = New-Object System.Drawing.Bitmap 640, 360; $g = [System.Drawing.Graphics]::FromImage($i); $g.Clear([System.Drawing.Color]::FromArgb(200, 60, 30)); $i.Save("$pwd\out\wall.png"); $g.Dispose(); $i.Dispose()
[W]::SystemParametersInfo(20, 0, "$pwd\out\wall.png", 3) | Out-Null
$t = ''; for ($k = 0; $k -lt 60; $k++) { $c = Pixel 200 ($SH - 20); $t += " $($c.R),$($c.G),$($c.B)"; Start-Sleep -m 100 }; Say "glass over 6 s:$t"
$q1 = Pixel 200 ($SH - 20); Say "glass before: $($q0.R),$($q0.G),$($q0.B)  with a red wallpaper: $($q1.R),$($q1.G),$($q1.B)"
Check ($q1.R -gt $q1.B + 25) 'the glass takes the color of a new wallpaper'; Shot 'red-wallpaper'
while ((Get-Date).Second -lt 59) { Start-Sleep -m 100 }; while ((Get-Date).Second -ne 0) { Start-Sleep -m 5 }
Burst 'clock' 16 20 ($scr.Width - 130) ($SH - 48) 130 48
Idle 'calm add-ons'
Start-Process ./Breeze.exe; Start-Sleep 2; $set = Find 'BreezeValg'; Check ($set -ne [IntPtr]::Zero) 'the Breeze window opens'
if ($set -ne [IntPtr]::Zero) { $r = Rect $set; [W]::SetCursorPos($r.l + 200, $r.t + 300) | Out-Null; Start-Sleep -m 300; Shot 'window'
  [W]::mouse_event(0x800, 0, 0, [uint32]4294966576, [UIntPtr]::Zero); Start-Sleep 1; Shot 'window-scrolled'; Say ("window open: " + (Use $b))
  [W]::PostMessage($set, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null; Start-Sleep 1 }
Finish
}
if ($env:PART -eq 'all') {
& { Start-Process notepad; Start-Process explorer 'C:\Windows'; Start-Sleep 5 }  # Notepad is closed again below, so it opens quickly later
Say '--- everything on'
Settings ($calm + @{ spotlight = 1; glow = 1; dockopen = 1; dockopentime = 600; switcher = 1; corners = 18 })
foreach ($h in Notes) { [W]::PostMessage($h, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null }; Start-Sleep 1
$ex = [W]::Visible('CabinetWClass'); if ($ex.Count) { [W]::MoveWindow($ex[0], 500, 160, 800, 500, $true) | Out-Null }
[W]::ShowWindow($ex[0], 6) | Out-Null; Start-Sleep 1; $plain = Light (Pixel 60 500); [W]::ShowWindow($ex[0], 9) | Out-Null; Start-Sleep 1
Begin
Start-Sleep 1; [W]::SetForegroundWindow($ex[0]) | Out-Null; Start-Sleep 1; Shot 'spotlight'
$dim = Light (Pixel 60 500); $u = Under 60 500; Say "wallpaper brightness $plain, with Spotlight $dim. Under the pointer there: $u"
Check ($dim -lt $plain * .8) 'Spotlight dims the wallpaper'
Check ($u -notlike 'Breeze*') 'clicks go through the dimming'
Click (IconX 1) $barY; $seen = $true; $f = @(); for ($k = 0; $k -lt 60; $k++) { $seen = $seen -and [W]::IsWindowVisible($dock); Start-Sleep -m 15 }; Check $seen 'the dock stays while the window grows'; foreach ($h in Notes) { [W]::PostMessage($h, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null }; Start-Sleep 1
# One point where the new window will be, and where the window really is, sampled as fast as possible
Click (IconX 1) $barY; $t0 = Get-Date; $s = ''; $log = ''; $parked = $false; while (((Get-Date) - $t0).TotalMilliseconds -lt 2500) { $v = Light (Pixel 300 300); $s += $(if ($v -gt 225) { 'W' } else { '.' }); $log += " $([int]((Get-Date) - $t0).TotalMilliseconds):$v/$(@(Notes | ForEach-Object { (Rect $_).t }) -join ',')"; if (-not $parked) { foreach ($h in Notes) { if ((Rect $h).t -ge $SH) { $parked = $true } } } }
Say "point under the new window: $s"; Say "ms:brightness/window top:$log"; Check ($s -match '^\.+W+$') 'the window appears once, without a blink'; Check $parked 'and grows out of its icon'
foreach ($h in Notes) { Check (-not ([W]::GetWindowLong($h, -20) -band 0x80000)) 'the window is back to normal afterwards'; [W]::PostMessage($h, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null }; Start-Sleep 1
Click (IconX 1) $barY; Burst 'open' 14 10; Start-Sleep 2; Shot 'opened'
$nw = Notes; Check ($nw.Count -eq 1) 'Notepad opened from the dock'
if ($nw.Count) { $r = Rect $nw[0]; Say "new window ends at $($r.l),$($r.t)-$($r.r),$($r.b)"; Check ($r.t -ge 0 -and $r.t -lt $SH - 100) 'the new window is back on the screen'; Check ((Front) -eq $nw[0]) 'and is in front' }
[W]::SetCursorPos(1500, 300) | Out-Null; Start-Sleep 1; Check ([W]::Visible('BreezeKort').Count -eq 0) 'no preview is left open'
function Theirs { [W]::Visible('XamlExplorerHostIslandWindow').Count }
$f0 = Front
Key 0x12; Key 9; Key 9 $true; Start-Sleep -m 700; Shot 'switcher'
Check ([W]::Visible('BreezeKort').Count -eq 1) 'Alt+Tab shows the glass switcher'; Check ((Theirs) -eq 0) 'and not the one in Windows'
Key 9; Key 9 $true; Start-Sleep -m 250; Shot 'switcher-next'; Key 0x1B; Key 0x1B $true; Start-Sleep -m 500; Check (([W]::Visible('BreezeKort').Count -eq 0) -and ((Front) -eq $f0)) 'Esc closes it and changes nothing'; Key 0x12 $true; Start-Sleep -m 300; Key 0x12; Key 9; Key 9 $true; Start-Sleep -m 400; Key 9; Key 9 $true; Start-Sleep -m 100; Key 0x10; Key 9; Key 9 $true; Key 0x10 $true; Start-Sleep -m 250
Key 0x12 $true; Start-Sleep -m 900
Check ((Front) -ne $f0) 'letting go of Alt switches window'; Check ([W]::Visible('BreezeKort').Count -eq 0) 'the switcher closes'
$f0 = Front; Key 0x12; Key 9; Key 9 $true; Key 0x12 $true; Start-Sleep -m 700; Check ((Front) -ne $f0) 'a quick Alt+Tab switches too'; Shot 'after-switch'
# A window that maximizes itself while it grows
foreach ($h in Notes) { [W]::PostMessage($h, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null }; Start-Sleep 1
Click (IconX 1) $barY; $nw = @(); for ($k = 0; $k -lt 200 -and -not $nw.Count; $k++) { Start-Sleep -m 10; $nw = Notes }
Start-Sleep -m 150; [W]::ShowWindow($nw[0], 3) | Out-Null; Start-Sleep 2; $r = Rect $nw[0]; Say "maximized itself: $($r.l),$($r.t)-$($r.r),$($r.b)"
Check ($r.t -le 0 -and $r.r -ge $scr.Width) 'a window that maximizes itself stays maximized'
[W]::ShowWindow($nw[0], 9) | Out-Null; Start-Sleep 1; $r = Rect $nw[0]; Check ($r.t -ge 0 -and $r.t -lt $SH - 100) 'and restores to a place on the screen'
# An open dialog, and a window that is always on top
$wsh = New-Object -ComObject WScript.Shell; [W]::SetForegroundWindow($nw[0]) | Out-Null; Start-Sleep -m 400; $wsh.SendKeys('^o'); Start-Sleep 2; $dlg = Front; $isDlg = [W]::Cls($dlg) -eq '#32770'; Say "dialog open: $isDlg"
Key 0x12; Key 9; Key 9 $true; Key 0x12 $true; Start-Sleep -m 900; $away = Front; Key 0x12; Key 9; Key 9 $true; Key 0x12 $true; Start-Sleep -m 900
if ($isDlg) { Check ($away -ne $dlg -and (Front) -eq $dlg) 'Alt+Tab back gives the open dialog the keyboard'; [W]::PostMessage($dlg, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null; Start-Sleep 1 }
Add-Type -AssemblyName System.Windows.Forms; $top = New-Object System.Windows.Forms.Form; $top.Text = 'Always on top'; $top.TopMost = $true; $top.Show(); [System.Windows.Forms.Application]::DoEvents()
[W]::SetForegroundWindow($ex[0]) | Out-Null; Start-Sleep -m 500; [W]::SetForegroundWindow($nw[0]) | Out-Null; Start-Sleep -m 500; $f0 = Front
Key 0x12; Key 9; Key 9 $true; Key 0x12 $true; for ($k = 0; $k -lt 9; $k++) { Start-Sleep -m 100; [System.Windows.Forms.Application]::DoEvents() }
Check ($f0 -eq $nw[0] -and (Front) -eq $ex[0]) 'an always-on-top window does not get in the way of Alt+Tab'; $top.Close()
if ($nw.Count) { [W]::ShowWindow($nw[0], 6) | Out-Null; Start-Sleep 1; [W]::SetCursorPos((IconX 1), $barY) | Out-Null; Start-Sleep -m 1200; Shot 'preview-minimized' }
Idle 'everything'
for ($k = 0; $k -lt 60; $k++) { [W]::SetCursorPos((IconX ($k % 3 + 1)), $barY) | Out-Null; Start-Sleep -m 330; if ($k -eq 5) { $u0 = Use $b } }
[W]::SetCursorPos(500, 300) | Out-Null; Start-Sleep 1; Say "after 6 previews: $u0"; Say "after 60 previews: $(Use $b)"
Check (-not $b.HasExited) 'still running'
Finish
Check ([W]::Visible('BreezeFlate').Count -eq 0) 'no Breeze windows left'
Key 0x12; Key 9; Key 9 $true; Start-Sleep 1; Shot 'windows-own-switcher'; Check ((Theirs) -gt 0) 'Alt+Tab is given back'; Key 0x12 $true; Start-Sleep 1
Shot 'after'
}
if ($env:PART -eq 'first') {
Say '--- first install: no settings, one app pinned to the Windows taskbar'
Remove-Item -Recurse -Force (Split-Path $iniPath) -ea 0
$pins = "$env:APPDATA\Microsoft\Internet Explorer\Quick Launch\User Pinned\TaskBar"; New-Item -ItemType Directory -Force $pins | Out-Null
Get-ChildItem $pins -Filter *.lnk | Remove-Item
$wsh = New-Object -ComObject WScript.Shell; $l = $wsh.CreateShortcut("$pins\Notepad.lnk"); $l.TargetPath = $note; $l.Save()
$script:pad = 92
# Black and white stripes behind the dock show whether the glass really blurs
$f = New-Object System.Windows.Forms.Form; $f.FormBorderStyle = 'None'; $f.StartPosition = 'Manual'; $f.Bounds = New-Object System.Drawing.Rectangle 100, ($SH - 200), 400, 200
$bmp = New-Object System.Drawing.Bitmap 400, 200; $g = [System.Drawing.Graphics]::FromImage($bmp); $g.Clear([System.Drawing.Color]::White); for ($x = 0; $x -lt 400; $x += 12) { $g.FillRectangle([System.Drawing.Brushes]::Black, $x, 0, 6, 200) }
$f.BackgroundImage = $bmp; $f.ShowInTaskbar = $false; $f.Show(); [System.Windows.Forms.Application]::DoEvents()
Begin; [System.Windows.Forms.Application]::DoEvents(); [W]::MoveWindow($f.Handle, 100, ($SH - 200), 400, 200, $true) | Out-Null; [System.Windows.Forms.Application]::DoEvents(); Start-Sleep 1; Shot 'first-start'  # Windows moved it up when the dock came
function Spread($y) { $v = 0..23 | ForEach-Object { Light (Pixel (250 + $_) $y) }; $v | Measure-Object -Min -Max -Average }
$in = Spread ($SH - 24); $out = Spread ($SH - 100); $spot = Light (Pixel 40 ($SH - 24)); Say "stripes beside the glass: $($out.Minimum)-$($out.Maximum). Through it: $($in.Minimum)-$($in.Maximum), middle $([int]$in.Average)"
Check (($in.Maximum - $in.Minimum) -lt 60) 'the glass blurs what is behind it'; Check ($in.Average -gt 55) 'and lets the light through'
$f.Close()
[W]::SetCursorPos((IconX 1), $barY) | Out-Null; Start-Sleep -m 1200; Check ([W]::Visible('BreezeKort').Count -eq 0) 'no preview: Live previews is off'; Shot 'hover'
$r0 = Rect (Find 'BreezeIkoner'); Check (($r0.b - $r0.t) -lt 62) 'icons do not grow: Magnification is off'
Click (IconX 1) $barY; Start-Sleep 4; $nw = Notes; Check ($nw.Count -eq 1) 'the pinned app opens'; Shot 'opened'
if ($nw.Count) { Click (IconX 1) $barY; Start-Sleep 1; Check ([W]::IsIconic($nw[0])) 'a click minimizes it'; Click (IconX 1) $barY; Start-Sleep 1; Check (-not [W]::IsIconic($nw[0])) 'and brings it back' }
$t0 = Get-Date; while ((Get-Date).Second -ne 1 -and ((Get-Date) - $t0).TotalSeconds -lt 62) { Start-Sleep -m 200 }; Shot 'clock'
Idle 'first install'
Start-Process ./Breeze.exe; Start-Sleep 2; $set = Find 'BreezeValg'; Check ($set -ne [IntPtr]::Zero) 'the Breeze window opens'; $r = Rect $set; [W]::SetCursorPos($r.l + 200, $r.t + 300) | Out-Null; Start-Sleep -m 700; Shot 'window'
Click ($r.r - 60) ($r.t + 180); Start-Sleep -m 700; Shot 'window-switched'
$ini = [IO.File]::ReadAllText($iniPath); Check ($ini -match 'forstorring=1') 'the switch in the window is saved at once'; Click ($r.r - 60) ($r.t + 180); Start-Sleep -m 500
[W]::PostMessage($set, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null; Start-Sleep 1
Finish
$ini = [IO.File]::ReadAllText($iniPath); $on = 'forstorring', 'genie', 'previews', 'wallpaper', 'edge', 'reflection', 'rolling', 'spotlight', 'glow', 'dockopen', 'switcher' | Where-Object { $ini -notmatch "(?m)^$_=0" }
Check (-not $on) "every add-on is off $on"; Check ($ini -match '(?m)^glass=1') 'the glass is Blurred'
Begin; Finish
}
Say "$script:bad failed"
exit [int]($script:bad -gt 0)
