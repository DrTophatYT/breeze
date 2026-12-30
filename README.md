# Breeze

A small dock for Windows 11 that takes the taskbar's place while it runs. One file, no installer, no Windhawk.

**Status:** tested on GitHub's Windows machines (Windows Server 2025, build 26100, one screen at 100 %), with real glass. Not tried yet: an ordinary Windows 11 PC, high-DPI screens and several screens.

## Start
1. Put `Breeze.exe` somewhere permanent on the PC, such as Documents.
2. Double-click it. Windows may warn about an unknown publisher because the file is not signed.
3. Right-click the dock and choose **Open Breeze**, or start `Breeze.exe` again.

If you used Glassdokk, it is closed and your settings carry over. You can delete `Glassdokk.exe` afterwards.

Apps pinned to the taskbar are added the first time. Some Store apps must be pinned again: open them, right-click the icon and choose **Pin to dock**.

## Add-ons
A new install starts with blurred glass and every add-on off. Turn on the ones you like; each has its own settings, and changes apply at once. If you already have Breeze, your own choices are kept.
- **Magnification:** icons grow and float up over the edge of the dock. **Float** sets how far. When off, icons stay still and nothing is redrawn while the pointer is over the dock.
- **Genie:** when off, Windows' own animation is used.
- **Live previews:** rest the pointer on an icon to see its windows live. Click one to bring it forward, middle-click or × to close it. If an app has several windows, a click on its icon shows them too.
- **Wallpaper tint:** the glass takes a calm version of the wallpaper's main color.
- **Edge light:** a soft light follows the pointer along the top of the dock.
- **Reflections:** icons are mirrored in the glass below them.
- **Rolling clock:** the digits that change roll over.
- **Spotlight**: dims everything behind the active window. Clicks go through.
- **Window glow**: a thin colored border on the active window. Needs Windows 11.
- **Open from the dock** (experimental): new windows grow out of their icon. The window is made see-through when it is created, so it does not show before the animation. Store apps and windows that cannot be caught in time open the ordinary way.
- **App switcher**: Alt+Tab shows live windows on glass. Turn it off or quit Breeze, and Windows' own Alt+Tab is back. Windows only gives Alt+Tab away through a keyboard hook, so while this is on, every key press passes through Breeze. It checks for Tab, Esc and the arrows, and stores nothing.

An add-on that is off has no windows, timers or memory of its own. One that is on draws only while something moves.

The add-ons are listed in `addons` in `ui.h`. The effects are in `fx.h`, and the maths they share with the browser version is in `core.h`.

## Look
**Dock settings > Round corners** makes the glass float inside the screen edges with round corners. 0 is off.

Icons get a lighter plate when the app is open, a clearer one when it is in front, and more light under the pointer.

## Use
- **Click:** open, bring forward or minimize. **Middle-click** or Shift+click: new window.
- **Right-click:** pin, move, close, open Breeze, quit.
- **Arrow on the right:** shows the Windows taskbar and its system icons until the pointer has been away for three seconds.
- **Clock:** notification center. **Sliders next to it:** quick settings.

If animations are turned off in Windows, the Breeze window changes without them too.

## Undo
Right-click > **Quit Breeze**. The Windows taskbar comes back as it was.

If the taskbar is missing after a crash, press Win+R, drag in `Breeze.exe` and add `--gjenopprett`. Restarting Windows Explorer in Task Manager also brings it back.

Settings are in `%LOCALAPPDATA%\Breeze\breeze.ini`, and finished icons in the `icons` folder beside it. To remove everything, turn off **Start with Windows**, then delete that folder and the exe.

## Limits
- Unless Open from the dock is on, brand-new windows open with Windows' own animation. Genie runs when minimizing and when a window is brought back from the dock.
- Minimized windows show their icon in previews if Windows has no picture of them.
- In the browser version, use Option+Tab on a Mac, or right-click the desktop and choose **Show app switcher**. On Windows, Alt+Tab never reaches the browser.
- While Genie is on, Windows' minimize and maximize animation is off.
- Windows decides the blur strength. You choose between blurred, frosted (denser and darker), clear and solid. When Windows turns transparency off, for example to save battery, the glass becomes a solid color.
- The dock is on the main screen only, with no badges.
- Programs running as administrator cannot be minimized or restored from the dock. While one is in front, Alt+Tab shows Windows' own switcher.
- The Breeze window works with the keyboard, but screen readers cannot read it yet.

## Build
`ZIG=/path/to/zig ./bygg.sh`. Tests: `clang++ -std=c++17 test/test.cpp -o t && ./t`. `test/vis.cpp` draws the window on a Mac. `test/windows.ps1` uses the real program on GitHub's Windows machines after every push.

`web/bygg-web.sh out.html` makes the browser version from the same `ui.h` and `core.h`.

Titles use Marcellus by Astigmatic, under the SIL Open Font License (`OFL.txt`). `verktoy/lag-skrift.cpp` turns the font into `skrift.h`.
