// Breeze: en liten dokk for Windows 11. Ingen kode lastes inn i andre programmer.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <initguid.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <propsys.h>
#include <propkey.h>
#include <dwmapi.h>
// The only C runtime function used that the compiler does not bring along itself.
extern "C" size_t wcslen(const wchar_t* s) { size_t n = 0; while (s[n]) n++; return n; }
#include "ui.h"

#define APP L"Breeze"
enum { WM_REBUILD = WM_APP + 1, WM_APPBAR, WM_SETTINGS };
enum { T_REBUILD = 1, T_CLOCK, T_TRAY, T_REHIDE, T_PREV, T_OPEN, T_TRIM, T_WALL, T_GROW };

static const int MAXI = 48, MAXW = 16, BAR = 48, SLOT = 46, STRIPS = 96;
struct Item {
    wchar_t key[MAX_PATH], launch[MAX_PATH];
    wchar_t alias[MAX_PATH], app[128];  // the program a launcher really starts, and the app ID of a pin that shares its program with others
    HWND win[MAXW];
    int nw, had, id;
    float H;  // how lit the plate behind the icon is
    bool pinned;
    uint32_t* bmp;
    float S, O, X, W, A;  // skala, flytting, plass på skjermen, strek under ikonet: bredde og farge
    double bounce;
};
static Item items[MAXI], startItem;
static int nItems;

static HINSTANCE hInst;
static HWND hGlass, hIcons, hSide, hRim, hSet, hFront;
static Ui ui;
static UINT msgShell, msgTaskbar, msgOpen;
static wchar_t ini[MAX_PATH];
static int dpi = 96, iconSrc, barH, winW, winH, scrX, scrY, scrW, scrH;
static float slotW, margin;
static bool light, inside, trayShown, fullscreen, trackIcons, trackGlass, trackSide, quitting, needDraw, menuOpen;
static float mouseX, focusK, iconA;
static bool uiBusy;
static double lastT, trayT, qpf;
static HWINEVENTHOOK minHook;
static HDC memDC;
static HBITMAP dib;
static Canvas cv;

static float magNow() { return C(MAGON) ? C(MAG) / 100.f : 1; }  // tillegget av: ingen forstørring
static int S(float v) { return iround(v * dpi / 96); }
static double now() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart * qpf; }
static bool same(const wchar_t* a, const wchar_t* b) { return !lstrcmpiW(a, b); }
static const wchar_t* base(const wchar_t* p) { const wchar_t* r = p; for (; *p; p++) if (*p == '\\' || *p == '/') r = p + 1; return r; }

static int iniInt(const wchar_t* s, const wchar_t* k, int d) { return GetPrivateProfileIntW(s, k, d, ini); }
static void iniSet(const wchar_t* s, const wchar_t* k, int v) { wchar_t b[16]; wsprintfW(b, L"%d", v); WritePrivateProfileStringW(s, k, b, ini); }
// All settings are read and written in one go. Windows rewrites the whole file for every single value otherwise.
static int savedCfg[NSET];
static void saveCfg() {
    bool same = true; for (int i = 0; i < NSET; i++) same &= savedCfg[i] == C(i);
    if (same) return;
    static wchar_t b[2048]; wchar_t* p = b;
    for (int i = 0; i < NSET; i++) { p += wsprintfW(p, L"%s=%d", cfg[i].key, C(i)) + 1; savedCfg[i] = C(i); }
    *p = 0;
    WritePrivateProfileSectionW(L"valg", b, ini);
}
static void readCfg() {
    static wchar_t b[4096]; b[0] = b[1] = 0;
    GetPrivateProfileSectionW(L"valg", b, 4096, ini);
    for (int i = 0; i < NSET; i++) { C(i) = cfg[i].def; savedCfg[i] = -1; }
    for (wchar_t* p = b; *p; p += lstrlenW(p) + 1) {
        wchar_t* e = p; while (*e && *e != '=') e++;
        if (!*e) continue;
        *e = 0; int v = 0; const wchar_t* q = e + 1; while (*q == ' ') q++;
        for (; *q >= '0' && *q <= '9' && v < 100000; q++) v = v * 10 + *q - '0';
        for (int i = 0; i < NSET; i++) if (same(p, cfg[i].key)) { savedCfg[i] = v; C(i) = v < cfg[i].lo ? cfg[i].lo : v > cfg[i].hi ? cfg[i].hi : v; }
        *e = '=';
    }
}
static void loadCfg() {
    wchar_t dir[MAX_PATH];
    if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, dir)) || lstrlenW(dir) > MAX_PATH - 40) lstrcpyW(dir, L".");
    lstrcatW(dir, L"\\" APP);
    CreateDirectoryW(dir, 0);
    wsprintfW(ini, L"%s\\breeze.ini", dir);
    wchar_t was[MAX_PATH];  // valg fra den gamle versjonen, Glassdokk, følger med
    if (SUCCEEDED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, was)) && lstrlenW(was) < MAX_PATH - 40) {
        lstrcatW(was, L"\\Glassdokk\\glassdokk.ini");
        CopyFileW(was, ini, TRUE);
    }
    HANDLE f = CreateFileW(ini, GENERIC_WRITE, 0, 0, CREATE_NEW, 0, 0);  // UTF-16, så æøå i stier virker
    if (f != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(f, "\xFF\xFE", 2, &w, 0); CloseHandle(f); }
    readCfg();
}
static void savePins() {
    WritePrivateProfileStringW(L"festet", 0, 0, ini);
    int n = 0;
    for (int i = 0; i < nItems; i++) if (items[i].pinned) {
        wchar_t k[16];
        wsprintfW(k, L"n%d", n); WritePrivateProfileStringW(L"festet", k, items[i].key, ini);
        wsprintfW(k, L"s%d", n); WritePrivateProfileStringW(L"festet", k, items[i].launch, ini);
        wsprintfW(k, L"a%d", n); if (items[i].alias[0]) WritePrivateProfileStringW(L"festet", k, items[i].alias, ini);
        wsprintfW(k, L"m%d", n++); if (items[i].app[0]) WritePrivateProfileStringW(L"festet", k, items[i].app, ini);
    }
    iniSet(L"festet", L"antall", n);
}

// --- Windows sin egen oppgavelinje ------------------------------------------
static HWND tray() { return FindWindowW(L"Shell_TrayWnd", 0); }
static UINT barState(UINT msg, LPARAM v) {
    APPBARDATA d = {sizeof d}; d.hWnd = tray(); d.lParam = v;
    return (UINT)SHAppBarMessage(msg, &d);
}
static void setMinAnim(int on) { ANIMATIONINFO a = {sizeof a, on}; SystemParametersInfoW(SPI_SETANIMATION, sizeof a, &a, 0); }
static void hideTray() { HWND t = tray(); if (t && IsWindowVisible(t)) ShowWindowAsync(t, SW_HIDE); }
static void takeOver() {
    // Den opprinnelige tilstanden lagres, så den kan settes tilbake også etter en krasj.
    if (!iniInt(L"tilstand", L"aktiv", 0)) {
        ANIMATIONINFO a = {sizeof a, 1};
        SystemParametersInfoW(SPI_GETANIMATION, sizeof a, &a, 0);
        iniSet(L"tilstand", L"linje", barState(ABM_GETSTATE, 0));
        iniSet(L"tilstand", L"animasjon", a.iMinAnimate != 0);
        iniSet(L"tilstand", L"aktiv", 1);
    }
    barState(ABM_SETSTATE, ABS_AUTOHIDE);
    hideTray();
}
static void giveBack() {
    if (!iniInt(L"tilstand", L"aktiv", 0)) return;
    barState(ABM_SETSTATE, iniInt(L"tilstand", L"linje", 0));
    if (HWND t = tray()) ShowWindowAsync(t, SW_SHOWNA);
    setMinAnim(iniInt(L"tilstand", L"animasjon", 1));
    iniSet(L"tilstand", L"aktiv", 0);
}
static void crashFx();
static LONG WINAPI onCrash(EXCEPTION_POINTERS*) { crashFx(); giveBack(); return EXCEPTION_EXECUTE_HANDLER; }

// Windows' shell is only needed while icons, shortcuts and the wallpaper are read. Letting go of it afterwards frees its memory and handles.
struct Com { Com() { CoInitializeEx(0, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); } ~Com() { CoUninitialize(); } };

// --- Ikoner -----------------------------------------------------------------
static bool iconPixels(HICON h, int s, uint32_t* out) {
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), s, -s, 1, 32, BI_RGB}}; bool ok = false;
    uint32_t* p = 0; HDC dc = CreateCompatibleDC(0); HBITMAP b = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void**)&p, 0, 0);
    if (dc && b) {
        HGDIOBJ o = SelectObject(dc, b);
        DrawIconEx(dc, 0, 0, h, s, s, 0, 0, DI_NORMAL); GdiFlush();
        for (int i = 0; i < s * s && !ok; i++) ok = p[i] >> 24;
        if (ok) shrink(p, s, out, iconSrc);
        SelectObject(dc, o);
    }
    if (b) DeleteObject(b);
    if (dc) DeleteDC(dc);
    return ok;
}
// Reads the icon straight from a program file, without starting the shell. False if it has none with transparency.
static bool exeIcon(const wchar_t* path, uint32_t* out) {
    int n = lstrlenW(path), s = iconSrc <= 48 ? 48 : 256; HICON h = 0;
    if (n < 5 || !same(path + n - 4, L".exe") || iconSrc > s || PrivateExtractIconsW(path, 0, s, s, &h, 0, 1, 0) != 1 || !h) return false;
    bool ok = iconPixels(h, s, out);
    DestroyIcon(h);
    return ok;
}
// Icons from shortcuts need the shell, so the finished picture is kept beside the settings until the shortcut or the program changes.
struct IconHead { DWORD magic, size; FILETIME link, prog; };
static bool iconStamp(const Item& it, IconHead& h, wchar_t* file) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    ZeroMemory(&h, sizeof h); h.magic = 0x315a5242; h.size = iconSrc;
    if (!GetFileAttributesExW(it.launch, GetFileExInfoStandard, &a)) return false;  // Store apps have no file to check
    h.link = a.ftLastWriteTime;
    if (GetFileAttributesExW(it.key, GetFileExInfoStandard, &a)) h.prog = a.ftLastWriteTime;
    uint32_t n = 2166136261u ^ iconSrc; for (const wchar_t* p = it.launch; *p; p++) n = (n ^ *p) * 16777619u;
    lstrcpyW(file, ini); wsprintfW(file + (base(ini) - ini), L"icons\\%08x.bin", n);
    return true;
}
static bool iconRead(const wchar_t* file, const IconHead& want, uint32_t* px) {
    HANDLE f = CreateFileW(file, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (f == INVALID_HANDLE_VALUE) return false;
    IconHead h; DWORD n = 0, m = 0, len = iconSrc * iconSrc * 4; bool ok = ReadFile(f, &h, sizeof h, &n, 0) && n == sizeof h;
    ok = ok && h.magic == want.magic && h.size == want.size && !CompareFileTime(&h.link, &want.link) && !CompareFileTime(&h.prog, &want.prog) && ReadFile(f, px, len, &m, 0) && m == len;
    CloseHandle(f);
    if (!ok) ZeroMemory(px, len);
    return ok;
}
static void iconWrite(wchar_t* file, const IconHead& h, const uint32_t* px) {
    wchar_t* e = (wchar_t*)base(file) - 1; *e = 0; CreateDirectoryW(file, 0); *e = '\\';
    HANDLE f = CreateFileW(file, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD n;
    if (f == INVALID_HANDLE_VALUE) return;
    WriteFile(f, &h, sizeof h, &n, 0); WriteFile(f, px, iconSrc * iconSrc * 4, &n, 0); CloseHandle(f);
}
static uint32_t hexOf(const wchar_t* p) { uint32_t v = 0; for (; *p; p++) v = v * 16 + (*p <= '9' ? *p - '0' : (*p | 32) - 'a' + 10); return v; }
static void loadIcon(Item& it) {
    if (it.bmp) { HeapFree(GetProcessHeap(), 0, it.bmp); it.bmp = 0; }
    it.bmp = (uint32_t*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, iconSrc * iconSrc * 4);
    if (!it.bmp) return;
    if (exeIcon(it.launch, it.bmp)) return;
    if (it.key[0] == '#') {  // a program Windows will not tell us about: use the icon its window shows
        HWND w = (HWND)(LONG_PTR)hexOf(it.key + 1); DWORD_PTR h = 0;
        SendMessageTimeoutW(w, WM_GETICON, ICON_BIG, 0, SMTO_ABORTIFHUNG, 100, &h);
        if (!h) h = GetClassLongPtrW(w, GCLP_HICON);
        if (h && iconPixels((HICON)h, iconSrc > 48 ? iconSrc : 48, it.bmp)) return;
        Canvas c = {it.bmp, iconSrc, iconSrc}; fillRound(c, iconSrc * .1f, iconSrc * .1f, iconSrc * .9f, iconSrc * .9f, iconSrc * .15f, 0x7a8699, 1);
        return;
    }
    IconHead head; wchar_t file[MAX_PATH + 24]; bool keep = iconStamp(it, head, file);
    if (keep && iconRead(file, head, it.bmp)) return;
    Com com;
    IShellItemImageFactory* f = 0;
    HBITMAP b = 0;
    const wchar_t* from[2] = {it.launch, it.key};
    for (int i = 0; i < 2 && !b; i++) {
        if (SUCCEEDED(SHCreateItemFromParsingName(from[i], 0, IID_IShellItemImageFactory, (void**)&f))) {
            SIZE s = {iconSrc, iconSrc};
            if (FAILED(f->GetImage(s, SIIGBF_ICONONLY, &b))) b = 0;
            f->Release();
        }
    }
    BITMAP bm = {};
    if (b && GetObjectW(b, sizeof bm, &bm) && bm.bmWidth > 0 && bm.bmHeight > 0 && bm.bmWidth <= iconSrc && bm.bmHeight <= iconSrc) {
        uint32_t* tmp = (uint32_t*)HeapAlloc(GetProcessHeap(), 0, bm.bmWidth * bm.bmHeight * 4);
        BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), bm.bmWidth, -bm.bmHeight, 1, 32, BI_RGB}};
        HDC dc = GetDC(0);
        if (tmp && GetDIBits(dc, b, 0, bm.bmHeight, tmp, &bi, DIB_RGB_COLORS)) {
            bool alpha = false;
            for (int i = 0; i < bm.bmWidth * bm.bmHeight; i++) alpha |= (tmp[i] >> 24) != 0;
            int ox = (iconSrc - bm.bmWidth) / 2, oy = (iconSrc - bm.bmHeight) / 2;
            for (int y = 0; y < bm.bmHeight; y++) for (int x = 0; x < bm.bmWidth; x++)
                it.bmp[(y + oy) * iconSrc + x + ox] = tmp[y * bm.bmWidth + x] | (alpha ? 0 : 0xff000000);
            if (keep) iconWrite(file, head, it.bmp);
        }
        ReleaseDC(0, dc);
        if (tmp) HeapFree(GetProcessHeap(), 0, tmp);
    } else {  // uten ikon: en nøytral brikke
        Canvas c = {it.bmp, iconSrc, iconSrc};
        fillRound(c, iconSrc * .1f, iconSrc * .1f, iconSrc * .9f, iconSrc * .9f, iconSrc * .15f, 0x7a8699, 1);
    }
    if (b) DeleteObject(b);
}
static void drawStart() {
    if (startItem.bmp) HeapFree(GetProcessHeap(), 0, startItem.bmp);
    startItem.bmp = (uint32_t*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, iconSrc * iconSrc * 4);
    if (!startItem.bmp) return;
    Canvas c = {startItem.bmp, iconSrc, iconSrc};
    float a = iconSrc * .08f, m = iconSrc / 2.f, g = iconSrc * .03f, e = iconSrc - a;
    fillRound(c, a, a, m - g, m - g, g, 0x4cc2ff, 1); fillRound(c, m + g, a, e, m - g, g, 0x4cc2ff, 1);
    fillRound(c, a, m + g, m - g, e, g, 0x2aa5ee, 1); fillRound(c, m + g, m + g, e, e, g, 0x2aa5ee, 1);
}

// --- Vinduer og festede apper -----------------------------------------------
static bool appId(HWND h, wchar_t* out, int n) {
    Com com;
    IPropertyStore* ps = 0; bool ok = false;
    if (FAILED(SHGetPropertyStoreForWindow(h, IID_IPropertyStore, (void**)&ps))) return false;
    PROPVARIANT v; PropVariantInit(&v);
    if (SUCCEEDED(ps->GetValue(PKEY_AppUserModel_ID, &v)) && v.vt == VT_LPWSTR && lstrlenW(v.pwszVal) < n - 20) {
        wsprintfW(out, L"shell:AppsFolder\\%s", v.pwszVal); ok = true;
    }
    PropVariantClear(&v); ps->Release();
    return ok;
}
static const wchar_t* APPS = L"shell:AppsFolder\\";
// What a window belongs to: a program file, a Store app, or the window itself when Windows will not say. `path` gets the file.
static bool winKey(HWND h, wchar_t* out, wchar_t* path, bool* frame) {
    typedef LONG(WINAPI * Fn)(HANDLE, UINT32*, PWSTR);
    static Fn appOf = (Fn)(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetApplicationUserModelId");
    DWORD pid = 0, n = MAX_PATH;
    path[0] = 0; *frame = false;
    GetWindowThreadProcessId(h, &pid);
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, 0, pid);
    if (!p || !QueryFullProcessImageNameW(p, 0, path, &n)) { if (p) CloseHandle(p); path[0] = 0; wsprintfW(out, L"#%x", (UINT)(UINT_PTR)h); return true; }
    lstrcpyW(out, path);
    if (same(base(path), L"ApplicationFrameHost.exe")) { CloseHandle(p); *frame = true; return appId(h, out, MAX_PATH); }
    wchar_t id[130] = L""; UINT32 len = 130;
    if (appOf && !appOf(p, &len, id) && id[0]) wsprintfW(out, L"%s%s", APPS, id);  // the same name its pin has, and it survives updates
    CloseHandle(p);
    return true;
}
static bool isAppWindow(HWND h) {
    if (!IsWindowVisible(h)) return false;
    if (!GetWindowTextLengthW(h)) {  // helper windows have neither title nor frame, or no size
        RECT r; if ((GetWindowLongW(h, GWL_STYLE) & WS_CAPTION) != WS_CAPTION || (!IsIconic(h) && (!GetWindowRect(h, &r) || r.right - r.left < 40 || r.bottom - r.top < 40))) return false;
    }
    LONG ex = GetWindowLongW(h, GWL_EXSTYLE);
    if (!(ex & WS_EX_APPWINDOW) && ((ex & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) || GetWindow(h, GW_OWNER))) return false;
    DWORD cloaked = 0;
    DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked);
    return !cloaked;
}
static Item* findKey(const wchar_t* k) { for (int i = 0; i < nItems; i++) if (same(items[i].key, k)) return &items[i]; return 0; }
static Item* findWin(HWND h) {
    for (int i = 0; i < nItems; i++) for (int j = 0; j < items[i].nw; j++) if (items[i].win[j] == h) return &items[i];
    return 0;
}
static Item* addItem(const wchar_t* key, const wchar_t* launch, bool pinned) {
    if (nItems == MAXI || lstrlenW(key) >= MAX_PATH || lstrlenW(launch) >= MAX_PATH) return 0;
    Item& it = items[nItems++];
    ZeroMemory(&it, sizeof it);
    lstrcpyW(it.key, key); lstrcpyW(it.launch, launch);
    static int ids; it.id = ++ids;
    it.pinned = pinned;  // S er 0, så ikonet vokser frem
    loadIcon(it);
    return &it;
}
static void removeItem(int i) {
    if (items[i].bmp) HeapFree(GetProcessHeap(), 0, items[i].bmp);
    for (; i < nItems - 1; i++) items[i] = items[i + 1];
    ZeroMemory(&items[--nItems], sizeof(Item));
}
// Finds the icon a window belongs to, also when its program is not the one that is pinned.
static int startedId; static double startedT;  // the icon last used to open something
static Item* ownerOf(HWND h, const wchar_t* key, const wchar_t* path) {
    bool ids = false; for (int i = 0; i < nItems; i++) ids |= items[i].app[0] != 0;
    wchar_t id[MAX_PATH], win[MAX_PATH + 2];
    if (ids && appId(h, id, MAX_PATH)) for (int i = 0; i < nItems; i++) if (items[i].app[0] && same(items[i].app, id + lstrlenW(APPS))) return &items[i];
    if (Item* it = findKey(key)) return it;
    if (!path[0]) return 0;
    for (int i = 0; i < nItems; i++) {
        Item& it = items[i];
        if (it.alias[0] && same(it.alias, path)) return &it;
        if (same(base(it.key), L"Update.exe") && inFolderOf(path, it.key)) return &it;  // Discord and others start through their updater
        if (same(it.key, path)) {  // pinned by an older Breeze under a file name that changes with every update
            if (same(it.launch, path)) lstrcpyW(it.launch, key);
            lstrcpyW(it.key, key);
            if (it.pinned) savePins();
            return &it;
        }
    }
    // A launcher that hands over to another program: the first new window right after a click, from the same folder or an unknown one.
    GetWindowsDirectoryW(win, MAX_PATH); lstrcatW(win, L"\\");
    for (int i = 0; i < nItems; i++) {
        Item& it = items[i]; int n = lstrlenW(it.key);
        if (it.id != startedId || it.had || it.nw || now() - startedT > 15) continue;
        bool blind = n > 4 && same(it.key + n - 4, L".lnk");
        if (!blind && (inFolderOf(it.key, win) || !inFolderOf(path, it.key))) continue;
        lstrcpyW(it.alias, path); if (it.pinned) savePins();
        return &it;
    }
    return 0;
}
// Which icon a window belongs to never changes, so each program is looked up once and not on every switch of window.
static struct { HWND h; DWORD pid; int id; bool seen; } known[128];
static int nKnown;
static BOOL CALLBACK enumWin(HWND h, LPARAM) {
    if (h == hSet || !isAppWindow(h)) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    Item* it = 0; int k = 0;
    while (k < nKnown && known[k].h != h) k++;
    if (k < nKnown && known[k].pid == pid) for (int i = 0; i < nItems && !it; i++) if (items[i].id == known[k].id) it = &items[i];
    if (!it) {
        wchar_t key[MAX_PATH], path[MAX_PATH]; bool frame;
        if (!winKey(h, key, path, &frame)) return TRUE;
        it = ownerOf(h, key, path);
        if (!it) it = addItem(key, key, false);
        // Store apps share windows that Windows may hand to another app, so those are looked up every time.
        if (it && !frame && k < 128) { if (k == nKnown) nKnown++; known[k] = {h, pid, it->id, true}; }
    } else known[k].seen = true;
    if (it && it->nw < MAXW) it->win[it->nw++] = h;
    return TRUE;
}
// --- Pins on the Windows taskbar ---
static bool haveLaunch(const wchar_t* l) { for (int i = 0; i < nItems; i++) if (same(items[i].launch, l)) return true; return false; }
static bool storeApp(const wchar_t* id) { for (; *id; id++) if (*id == '!') return true; return false; }
static void pinLink(const wchar_t* path) {
    wchar_t target[MAX_PATH] = L"", args[512] = L"", id[128] = L"", key[MAX_PATH + 24];
    if (lstrlenW(path) >= MAX_PATH || haveLaunch(path) || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return;  // Windows' list may name shortcuts that are gone
    IShellLinkW* sl = 0; IPersistFile* pf = 0; IPropertyStore* ps = 0;
    if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl))) {
        if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, (void**)&pf))) {
            if (SUCCEEDED(pf->Load(path, STGM_READ))) {
                sl->GetPath(target, MAX_PATH, 0, 0); sl->GetArguments(args, 512);
                if (SUCCEEDED(sl->QueryInterface(IID_IPropertyStore, (void**)&ps))) {
                    PROPVARIANT v; PropVariantInit(&v);
                    if (SUCCEEDED(ps->GetValue(PKEY_AppUserModel_ID, &v)) && v.vt == VT_LPWSTR && lstrlenW(v.pwszVal) < 128) lstrcpyW(id, v.pwszVal);
                    PropVariantClear(&v); ps->Release();
                }
            }
            pf->Release();
        }
        sl->Release();
    }
    if (!target[0] && same(base(path), L"File Explorer.lnk")) { GetWindowsDirectoryW(target, MAX_PATH - 20); lstrcatW(target, L"\\explorer.exe"); }
    lstrcpyW(key, target[0] ? target : path);
    if (!target[0] && storeApp(id)) { wsprintfW(key, L"%s%s", APPS, id); id[0] = 0; }
    // Several pins can share one program, such as web apps in Chrome. Those are told apart by their app ID.
    int n = lstrlenW(target); bool shared = n > 10 && same(target + n - 10, L"_proxy.exe");
    if (findKey(key)) { if (!args[0] || !id[0]) return; shared = true; }
    if (shared) lstrcpyW(key, path); else id[0] = 0;
    if (findKey(key)) return;
    if (Item* it = addItem(key, path, true)) lstrcpyW(it->app, id);
}
static void pinStore(PCIDLIST_ABSOLUTE list) {  // one entry in Windows' own list
    IShellItem2* si = 0; wchar_t *path = 0, *id = 0, *target = 0, launch[MAX_PATH];
    if (FAILED(SHCreateItemFromIDList(list, IID_IShellItem2, (void**)&si))) return;
    if (SUCCEEDED(si->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) {
        int n = lstrlenW(path);
        if (n > 4 && same(path + n - 4, L".lnk")) pinLink(path);
        else if (n < MAX_PATH && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES && !haveLaunch(path) && !findKey(path)) addItem(path, path, true);
    } else if (SUCCEEDED(si->GetString(PKEY_AppUserModel_ID, &id)) && id && lstrlenW(id) < 200) {
        wsprintfW(launch, L"%s%s", APPS, id);
        if (FAILED(si->GetString(PKEY_Link_TargetParsingPath, &target))) target = 0;  // set for an ordinary program listed as an app
        const wchar_t* key = !storeApp(id) && target && target[0] && target[1] == ':' && lstrlenW(target) < MAX_PATH ? target : launch;
        if (!haveLaunch(launch) && !findKey(key)) addItem(key, launch, true);
    }
    CoTaskMemFree(path); CoTaskMemFree(id); CoTaskMemFree(target);
    si->Release();
}
// Takes along what is pinned to the Windows taskbar: first Windows' own list, which has the right order and the Store apps, then any shortcuts it lacks.
static void importPins() {
    Com com;
    const wchar_t* reg = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Taskband"; DWORD n = 0;
    if (!RegGetValueW(HKEY_CURRENT_USER, reg, L"Favorites", RRF_RT_REG_BINARY, 0, 0, &n) && n && n < 1 << 20) {
        uint8_t* p = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, n); int at = 0, pos = 0;
        if (p && !RegGetValueW(HKEY_CURRENT_USER, reg, L"Favorites", RRF_RT_REG_BINARY, 0, p, &n)) while (nextPin(p, (int)n, at, pos)) pinStore((PCIDLIST_ABSOLUTE)(p + pos));
        if (p) HeapFree(GetProcessHeap(), 0, p);
    }
    wchar_t dir[MAX_PATH], path[MAX_PATH];
    if (FAILED(SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, dir))) return;
    const wchar_t* sub = L"\\Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\TaskBar\\";
    if (lstrlenW(dir) + lstrlenW(sub) > MAX_PATH - 8) return;
    lstrcatW(dir, sub);
    wsprintfW(path, L"%s*.lnk", dir);
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW(path, &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        if (lstrlenW(dir) + lstrlenW(fd.cFileName) >= MAX_PATH) continue;
        wsprintfW(path, L"%s%s", dir, fd.cFileName);
        pinLink(path);
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}
static void loadPins() {
    int n = iniInt(L"festet", L"antall", -1);
    for (int i = 0; i < n && i < MAXI; i++) {
        wchar_t k[16], key[MAX_PATH], la[MAX_PATH];
        wsprintfW(k, L"n%d", i); GetPrivateProfileStringW(L"festet", k, L"", key, MAX_PATH, ini);
        wsprintfW(k, L"s%d", i); GetPrivateProfileStringW(L"festet", k, key, la, MAX_PATH, ini);
        if (!key[0] || findKey(key)) continue;
        Item* it = addItem(key, la, true); if (!it) break;
        wsprintfW(k, L"a%d", i); GetPrivateProfileStringW(L"festet", k, L"", it->alias, MAX_PATH, ini);
        wsprintfW(k, L"m%d", i); GetPrivateProfileStringW(L"festet", k, L"", it->app, 128, ini);
    }
    // First start, or first start after Breeze learned to find Store apps and web apps: add the pins that are missing, once.
    if (!iniInt(L"tilstand", L"festet2", 0)) { importPins(); savePins(); iniSet(L"tilstand", L"festet2", 1); }
}

// --- Oppsett av vinduene ----------------------------------------------------
static void applyGlass();
static int entries() { return nItems + (C(START) ? 1 : 0); }
static Item& entry(int i) { return C(START) ? (i ? items[i - 1] : startItem) : items[i]; }
static bool dockVisible() { return !trayShown && !fullscreen; }

static void drawSide(bool roll = false);
static void drawRim();
static void layout() {
    HMONITOR m = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(m, &mi);
    dpi = GetDpiForWindow(hGlass);
    barH = S(BAR);
    APPBARDATA ab = {sizeof ab}; ab.hWnd = hGlass; ab.uEdge = ABE_BOTTOM; ab.rc = mi.rcMonitor;
    int gap = C(ROUND) ? S(6) : 0;  // with round corners the glass floats a little inside the edges of the screen
    ab.rc.top = ab.rc.bottom - barH - gap;
    SHAppBarMessage(ABM_QUERYPOS, &ab);
    ab.rc.top = ab.rc.bottom - barH - gap;
    SHAppBarMessage(ABM_SETPOS, &ab);
    scrX = ab.rc.left + gap; scrY = ab.rc.top; scrW = ab.rc.right - ab.rc.left - 2 * gap; scrH = barH;
    int src = S((float)C(ICON) * magNow());
    if (src != iconSrc) {
        iconSrc = src < 8 ? 8 : src;
        drawStart();
        for (int i = 0; i < nItems; i++) loadIcon(items[i]);
    }
    int n = entries();
    float side = S(180);
    slotW = S(SLOT);
    if (n && slotW * n > scrW - 2 * side) slotW = (scrW - 2 * side) / n;
    float mag = magNow();
    margin = (mag - 1) * (S(C(RADIUS)) + slotW) + slotW;
    // Ikonene glir til ny plass når noe legges til, fjernes eller flyttes.
    if (!C(START)) startItem.X = startItem.S = 0;
    for (int i = 0; i < n; i++) {
        Item& it = entry(i); float x = scrW / 2.f + slotW * (i + .5f - n / 2.f);
        if (it.X) it.O = clampf(it.O + it.X - x, -margin + slotW / 2, margin - slotW / 2);
        it.X = x;
    }
    winW = (int)ceilf(slotW * n + 2 * margin);
    winH = barH + (int)ceilf(S(C(ICON)) * (mag - 1)) + S(12) + (mag > 1 ? S(C(LIFT)) : 0);
    if (!dib || cv.w != winW || cv.h != winH) {
        BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), winW, -winH, 1, 32, BI_RGB}};
        cv.px = 0;
        HBITMAP old = dib;
        dib = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void**)&cv.px, 0, 0);
        if (dib) { SelectObject(memDC, dib); if (old) DeleteObject(old); }
        else dib = old;
        cv.w = winW; cv.h = winH;
    }
    UINT f = SWP_NOACTIVATE | (dockVisible() ? SWP_SHOWWINDOW : SWP_HIDEWINDOW);
    SetWindowPos(hGlass, HWND_TOPMOST, scrX, scrY, scrW, scrH, f);
    static int cutW, cutR;
    int rad = S(C(ROUND));
    if (rad != cutR || (rad && cutW != scrW)) { cutR = rad; cutW = scrW; SetWindowRgn(hGlass, rad ? CreateRoundRectRgn(0, 0, scrW + 1, scrH + 1, 2 * rad, 2 * rad) : 0, TRUE); }
    applyGlass();
    drawRim();
    drawSide();
    needDraw = true;
}
static void present(HWND w, HDC dc, int x, int y, int cx, int cy) {
    POINT to = {x, y}, from = {0, 0}; SIZE sz = {cx, cy};
    BLENDFUNCTION b = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(w, 0, &to, &sz, dc, &from, 0, &b, ULW_ALPHA);
}
// The light edge around glass with round corners. It also covers the steps in the cut-out shape. Drawn once, then Windows keeps the picture.
static void drawRim() {
    if (!C(ROUND)) { ShowWindow(hRim, SW_HIDE); return; }
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), scrW, -scrH, 1, 32, BI_RGB}}; Canvas c = {0, scrW, scrH};
    HDC dc = CreateCompatibleDC(0); HBITMAP b = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void**)&c.px, 0, 0);
    if (dc && b) {
        HGDIOBJ o = SelectObject(dc, b);
        rimRound(c, 0, 0, (float)scrW, (float)scrH, (float)S(C(ROUND)), S(130) / 100.f, 0xffffff, light ? .85f : .42f, light ? .35f : .12f);
        present(hRim, dc, scrX, scrY, scrW, scrH); SelectObject(dc, o);
    }
    if (b) DeleteObject(b);
    if (dc) DeleteDC(dc);
    SetWindowPos(hRim, hIcons, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | (dockVisible() ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
}
// GDI draws white on black on a surface of its own, and the brightness is used as coverage. edge: where each character starts.
static bool textCov(HDC dc, const wchar_t* t, int w, int h, UINT fl, const wchar_t* face, int px, uint8_t* out, int* edge = 0) {
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}};
    uint32_t* p = 0; bool ok = false;
    HDC d2 = CreateCompatibleDC(dc);
    HBITMAP b = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void**)&p, 0, 0);
    HFONT f = CreateFontW(-px, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, face);
    if (d2 && b && f) {
        HGDIOBJ ob = SelectObject(d2, b), of = SelectObject(d2, f);
        SetTextColor(d2, 0xffffff); SetBkMode(d2, TRANSPARENT);
        RECT q = {0, 0, w, h};
        DrawTextW(d2, t, -1, &q, fl | DT_NOPREFIX);
        GdiFlush();
        for (int i = 0; i < w * h; i++) out[i] = (uint8_t)(p[i] >> 8);
        if (edge) { int n = lstrlenW(t); SIZE all = {}, z = {}; GetTextExtentPoint32W(d2, t, n, &all); for (int i = 0; i <= n; i++) { z.cx = 0; if (i) GetTextExtentPoint32W(d2, t, i, &z); edge[i] = w - all.cx + z.cx; } }
        SelectObject(d2, ob); SelectObject(d2, of); ok = true;
    }
    if (f) DeleteObject(f);
    if (b) DeleteObject(b);
    if (d2) DeleteDC(d2);
    return ok;
}
static void drawText(Canvas& c, HDC dc, const wchar_t* t, RECT r, UINT fl, const wchar_t* face, int px, uint32_t rgb) {
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w < 1 || h < 1) return;
    uint8_t* a = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, w * h);
    if (a && textCov(dc, t, w, h, fl, face, px, a))
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int X = x + r.left, Y = y + r.top;
            if (a[y * w + x] && X >= 0 && Y >= 0 && X < c.w && Y < c.h) c.px[Y * c.w + X] = over(c.px[Y * c.w + X], premul(rgb, a[y * w + x] / 255.f));
        }
    if (a) HeapFree(GetProcessHeap(), 0, a);
}
// Right side: arrow for the Windows taskbar, quick settings and the clock.
static struct { bool on; HDC dc; HBITMAP b; Canvas c; uint32_t* base; uint8_t *was, *is, *roll; double t0; RECT r; uint32_t ink; } R;  // the rolling clock
static wchar_t clockText[32];
static void sidePresent(HDC dc, Canvas& c) { present(hSide, dc, scrX + scrW - c.w, scrY, c.w, c.h); }
static void rollEnd() {
    if (R.base) HeapFree(GetProcessHeap(), 0, R.base);
    if (R.was) HeapFree(GetProcessHeap(), 0, R.was);
    if (R.dc) DeleteDC(R.dc);
    if (R.b) DeleteObject(R.b);
    R = {};
}
static void fxWake();
static void drawSide(bool roll) {
    rollEnd();
    int w = S(C(CLOCK) ? 168 : 72), h = barH;
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}};
    Canvas c = {0, w, h};
    HDC dc = CreateCompatibleDC(0);
    HBITMAP b = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void**)&c.px, 0, 0);
    if (dc && b) {
        HGDIOBJ old = SelectObject(dc, b);
        for (int i = 0; i < w * h; i++) c.px[i] = 0x01000000;  // invisible, but takes clicks
        uint32_t ink = light ? 0x1b1b1b : 0xffffff;
        drawText(c, dc, L"\xE70E", RECT{0, 0, S(32), h}, DT_CENTER | DT_VCENTER | DT_SINGLELINE, L"Segoe MDL2 Assets", S(12), ink);
        drawText(c, dc, L"\xE9E9", RECT{S(32), 0, S(68), h}, DT_CENTER | DT_VCENTER | DT_SINGLELINE, L"Segoe MDL2 Assets", S(16), ink);
        if (C(CLOCK)) {
            wchar_t t[32] = L"", d[32] = L"";
            GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, 0, 0, t, 32);
            GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, 0, 0, d, 32, 0);
            const UINT fl = DT_RIGHT | DT_VCENTER | DT_SINGLELINE;
            RECT tr = {S(72), S(5), w - S(12), h / 2 + S(1)};
            drawText(c, dc, d, RECT{S(72), h / 2, w - S(12), h - S(7)}, fl, L"Segoe UI", S(12), ink);
            int tw = tr.right - tr.left, th = tr.bottom - tr.top, n = lstrlenW(t), e0[33], e1[33];
            if (roll && clockText[0] && !same(t, clockText) && (R.base = (uint32_t*)HeapAlloc(GetProcessHeap(), 0, w * h * 4)) && (R.was = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, 2 * tw * th + tw))
                && textCov(dc, clockText, tw, th, fl, L"Segoe UI", S(12), R.was, e0) && textCov(dc, t, tw, th, fl, L"Segoe UI", S(12), R.was + tw * th, e1)) {
                R.is = R.was + tw * th; R.roll = R.is + tw * th;
                bool all = lstrlenW(clockText) != n;  // 9:59 to 10:00: everything moves
                for (int x = 0; x < tw; x++) R.roll[x] = all;
                for (int i = 0; !all && i < n; i++) if (t[i] != clockText[i]) for (int x = e0[i] < e1[i] ? e0[i] : e1[i]; x < (e0[i + 1] > e1[i + 1] ? e0[i + 1] : e1[i + 1]); x++) if (x >= 0 && x < tw) R.roll[x] = 1;
                CopyMemory(R.base, c.px, w * h * 4);
                R.on = true; R.dc = dc; R.b = b; R.c = c; R.r = tr; R.ink = ink; R.t0 = now(); lstrcpyW(clockText, t);
                fxWake(); dc = 0; b = 0;
            } else { rollEnd(); drawText(c, dc, t, tr, fl, L"Segoe UI", S(12), ink); lstrcpyW(clockText, t); }
        }
        if (dc) { sidePresent(dc, c); SelectObject(dc, old); }
    }
    if (b) DeleteObject(b);
    if (dc) DeleteDC(dc);
    ShowWindow(hSide, dockVisible() ? SW_SHOWNA : SW_HIDE);
    SYSTEMTIME st; GetLocalTime(&st);
    if (C(CLOCK) && dockVisible()) SetTimer(hGlass, T_CLOCK, (60 - st.wSecond) * 1000 - st.wMilliseconds + 30, 0); else KillTimer(hGlass, T_CLOCK);
}
static bool stepRoll(double t) {
    if (!R.on) return false;
    float q = clampf((float)((t - R.t0) * 1000 / C(ROLLMS)), 0, 1), e = 1 - (1 - q) * (1 - q) * (1 - q);
    int tw = R.r.right - R.r.left, th = R.r.bottom - R.r.top; float dy = th * .8f * e;
    CopyMemory(R.c.px, R.base, R.c.w * R.c.h * 4);
    auto at = [&](uint8_t* a, int x, float y) { int i = (int)floorf(y); float f = y - i; float u = i >= 0 && i < th ? a[i * tw + x] : 0, v = i + 1 >= 0 && i + 1 < th ? a[(i + 1) * tw + x] : 0; return (u + (v - u) * f) / 255; };
    for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) {
        float a = R.roll[x] ? fminf(1, at(R.was, x, y + dy) * (1 - e) + at(R.is, x, y + dy - th * .8f) * e) : R.is[y * tw + x] / 255.f;
        uint32_t& d = R.c.px[(y + R.r.top) * R.c.w + x + R.r.left]; if (a > .003f) d = over(d, premul(R.ink, a));
    }
    sidePresent(R.dc, R.c);
    if (q >= 1) { rollEnd(); return false; }
    return true;
}

// --- Dokk: ett bilde --------------------------------------------------------
static int hotIcon = -1;
static int hit(int x);
static bool stepDock(double t, float dt) {
    int n = entries();
    hotIcon = inside && !menuOpen ? hit((int)mouseX) : -1;
    static float ctr[MAXI + 1], sc[MAXI + 1], of[MAXI + 1];
    bool on = inside && C(MAGON) && dockVisible();
    float want = on ? 1 : 0;
    focusK = clampf(focusK + (on ? 1 : -1) * dt * 1000 / C(FADE), 0, 1);
    bool moving = focusK != want;
    for (int i = 0; i < n; i++) ctr[i] = margin + slotW * (i + .5f);
    dockTargets(n, ctr, slotW, mouseX, magNow(), (float)S(C(RADIUS)), C(SPACE) / 100.f, C(CURVE), focusK, sc, of);
    float al = 1 - expf(-C(LERP) * dt), soft = 1 - expf(-14 * dt), ic = (float)S(C(ICON));
    if (!iconA) iconA = ic;
    iconA += (ic - iconA) * soft; if (fabsf(ic - iconA) < .05f) iconA = ic; else moving = true;
    for (int i = 0; i < n; i++) {
        Item& it = entry(i);
        it.S += (sc[i] - it.S) * al; it.O += (of[i] - it.O) * al;
        if (fabsf(sc[i] - it.S) < .001f && fabsf(of[i] - it.O) < .05f) { it.S = sc[i]; it.O = of[i]; } else moving = true;
        bool act = false; for (int j = 0; j < it.nw; j++) act |= it.win[j] == hFront;
        float w = it.nw ? act ? 16 : 6 : 0;
        it.W += (w - it.W) * soft; it.A += (act - it.A) * soft;
        if (fabsf(w - it.W) < .05f && fabsf(act - it.A) < .01f) { it.W = w; it.A = act; } else moving = true;
        float lit = (it.nw ? act ? 1.f : .4f : 0) + (i == hotIcon ? .55f : 0);
        it.H += (lit - it.H) * soft; if (fabsf(lit - it.H) < .01f) it.H = lit; else moving = true;
        if (it.bounce) { if (t - it.bounce > .7) it.bounce = 0; moving = true; }
    }
    if (!cv.px) return false;
    ZeroMemory(cv.px, (SIZE_T)cv.w * cv.h * 4);
    int bx0 = (int)margin, bx1 = cv.w - (int)margin;
    for (int y = cv.h - barH; y < cv.h; y++) for (int x = bx0; x < bx1; x++) cv.px[y * cv.w + x] = 0x01000000;
    float bottom = cv.h - (barH - iconA) / 2;
    for (int i = 0; i < n; i++) {
        Item& it = entry(i);
        float size = iconA * it.S, x = ctr[i] + it.O, up = magNow() > 1 ? clampf((it.S - 1) / (magNow() - 1), 0, 1) * S(C(LIFT)) : 0;
        if (it.bounce) { float q = clampf((float)((t - it.bounce) / .7), 0, 1); up += fabsf(sinf(q * 6.2831853f)) * (1 - q * .75f) * S(10); }
        if (it.H > .01f) {  // the plate: open, in front, or under the pointer
            float w = slotW * fmaxf(1, it.S) - S(4), y = (float)cv.h - barH + S(4);
            fillRound(cv, x - w / 2, y, x + w / 2, (float)cv.h - S(4), (float)S(6), 0xffffff, (light ? .55f : .19f) * it.H);
        }
        if (it.bmp && C(REFL)) blitMirror(cv, it.bmp, iconSrc, x - size / 2, bottom + up + 1, size, (barH - iconA) / 2 - 1 - up, C(REFLA) / 100.f);
        if (it.bmp) blit(cv, it.bmp, iconSrc, x - size / 2, bottom - size - up, size);
        if (it.W > .4f) {
            float w = S(100) / 100.f * it.W, y = (float)cv.h - S(2);
            fillRound(cv, x - w / 2, y - S(3), x + w / 2, y, S(1.5f), lerpc(0x9a9a9a, light ? 0x005fb8 : 0x60cdff, it.A), clampf(it.W / 5, 0, 1));
        }
    }
    present(hIcons, memDC, scrX + (scrW - cv.w) / 2, scrY + barH - cv.h, cv.w, cv.h);
    if (dockVisible() != (bool)IsWindowVisible(hIcons)) ShowWindow(hIcons, dockVisible() ? SW_SHOWNA : SW_HIDE);
    return moving;
}

// --- Genie: Windows tegner striper av det levende vinduet, uten kopi i minnet --
static struct { bool on; HWND w, host; HTHUMBNAIL th[STRIPS]; SIZE src; GenieGeo g; float tt, to; bool restored; double t0; bool moved, zoomed; POINT home; int park; bool sent; double calm, there; GenieStrip was[STRIPS]; BYTE op; } G;  // moved: a new window waits below the screen

static void notFull(HWND h) { SetPropW(h, L"NonRudeHWND", (HANDLE)1); }  // tells Windows this is not a full-screen app
static void genieHome() {  // put a new window back where it opened, unless the app has moved it itself in the meantime
    if (!G.moved) return;
    G.moved = false;
    RECT r;
    if (!IsWindow(G.w) || !GetWindowRect(G.w, &r)) return;
    if (!!IsZoomed(G.w) == G.zoomed && !IsIconic(G.w)) {
        if (r.top == G.park) SetWindowPos(G.w, 0, G.home.x, G.home.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
        return;
    }
    WINDOWPLACEMENT p = {sizeof p};  // maximized or minimized since: only the place it returns to needs correcting
    if (!G.zoomed && GetWindowPlacement(G.w, &p) && p.rcNormalPosition.top > GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN)) {
        OffsetRect(&p.rcNormalPosition, G.home.x - p.rcNormalPosition.left, G.home.y - p.rcNormalPosition.top);
        p.flags |= WPF_ASYNCWINDOWPLACEMENT; SetWindowPlacement(G.w, &p);
    }
}
static void genieEnd() {
    genieHome();
    for (auto& t : G.th) if (t) { DwmUnregisterThumbnail(t); t = 0; }
    if (G.host) DestroyWindow(G.host);
    G.host = 0; G.on = false;
}
static void genieDraw() {
    BYTE op = (BYTE)(genieAlpha(G.tt) * 255 * (G.calm ? clampf(1 - (float)(now() - G.calm) / .1f, 0, 1) : 1));
    for (int i = 0; i < STRIPS; i++) {
        GenieStrip s = genieStrip(G.g, i, STRIPS, G.tt), &o = G.was[i];
        if (G.sent && op == G.op && s.l == o.l && s.t == o.t && s.r == o.r && s.b == o.b) continue;  // this strip stands still
        o = s;
        DWM_THUMBNAIL_PROPERTIES p = {};
        p.dwFlags = DWM_TNP_RECTDESTINATION | DWM_TNP_VISIBLE | DWM_TNP_OPACITY | (G.sent ? 0 : DWM_TNP_RECTSOURCE);
        p.rcDestination = RECT{s.l, s.t, s.r, s.b};
        p.rcSource = RECT{0, (LONG)(G.src.cy * i / STRIPS), G.src.cx, (LONG)(G.src.cy * (i + 1) / STRIPS)};
        p.fVisible = s.b > s.t && s.r > s.l;
        p.opacity = op;
        DwmUpdateThumbnailProperties(G.th[i], &p);
    }
    G.sent = true; G.op = op;
}
static RECT windowRect(HWND h) {
    RECT r;
    if (!IsIconic(h) && SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r))) return r;
    WINDOWPLACEMENT p = {sizeof p};
    GetWindowPlacement(h, &p);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(MonitorFromRect(&p.rcNormalPosition, MONITOR_DEFAULTTONEAREST), &mi);
    if (p.flags & WPF_RESTORETOMAXIMIZED) return mi.rcWork;
    r = p.rcNormalPosition;
    OffsetRect(&r, mi.rcWork.left - mi.rcMonitor.left, mi.rcWork.top - mi.rcMonitor.top);
    if (GetWindowLongW(h, GWL_STYLE) & WS_THICKFRAME) { int b = S(7); r.left += b; r.right -= b; r.bottom -= b; }
    return r;
}
static void veilOff(HWND h);
// Returnerer false hvis effekten ikke kan vises. Da gjør kalleren handlingen direkte.
static bool genieStart(HWND h, bool rising, Item* fresh = 0) {  // fresh: a window that just opened from this icon
    if ((!C(GENIE) && !fresh) || !dockVisible()) return false;
    if (G.on) {
        if (G.w == h) { if (rising || !G.moved) G.to = rising ? 0 : 1; return true; }  // snu midt i bevegelsen
        return false;
    }
    Item* it = fresh ? fresh : findWin(h);
    if (!it || IsHungAppWindow(h)) return false;
    RECT r = windowRect(h);
    float W = (float)(r.right - r.left), H = (float)(r.bottom - r.top);
    if (W < 40 || H < 40) return false;
    int idx = (int)(it - items) + (C(START) ? 1 : 0);
    float neck = clampf(W * .03f, (float)S(12), (float)S(60));
    float dx = scrX + (scrW - winW) / 2 + margin + slotW * (idx + .5f) + it->O, dy = (float)scrY;
    int x0 = (int)floorf(fminf((float)r.left, dx - neck)), x1 = (int)ceilf(fmaxf((float)r.right, dx + neck));
    int y0 = (int)fminf((float)r.top, dy), y1 = (int)fmaxf((float)r.bottom, dy);
    G.host = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, APP L"Flate", 0, WS_POPUP, x0, y0, x1 - x0, y1 - y0, 0, 0, hInst, 0);
    if (!G.host) return false;
    notFull(G.host);
    MARGINS mg = {-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(G.host, &mg);
    DWORD off = 1;
    DwmSetWindowAttribute(G.host, DWMWA_TRANSITIONS_FORCEDISABLED, &off, sizeof off);
    G.w = h;
    if (fresh) {  // first of all, so it is seen for as short a time as possible
        RECT o; DWORD_PTR x; GetWindowRect(h, &o);
        G.park = GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN) + 100;
        RECT q = {o.left, G.park, o.right, G.park + o.bottom - o.top};
        // Only if the app answers at once, and only if the parking place belongs to the same screen, so its scale stays the same.
        if (MonitorFromRect(&q, MONITOR_DEFAULTTONEAREST) != MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST) || !SendMessageTimeoutW(h, WM_NULL, 0, 0, SMTO_ABORTIFHUNG, 50, &x)) { genieEnd(); return false; }
        G.home = POINT{o.left, o.top}; G.zoomed = IsZoomed(h); G.moved = true;
        SetWindowPos(h, 0, o.left, G.park, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        veilOff(h);  // out of sight now, so it can be made visible again
    }
    for (auto& t : G.th) if (FAILED(DwmRegisterThumbnail(G.host, h, &t))) { t = 0; genieEnd(); return false; }
    if (FAILED(DwmQueryThumbnailSourceSize(G.th[0], &G.src)) || G.src.cx < 40 || G.src.cy < 40) { genieEnd(); return false; }
    G.g = GenieGeo{(float)r.left - x0, (float)r.top - y0, W, H, dx - x0, dy - y0, neck};
    G.tt = rising ? 1.f : 0.f; G.to = rising ? 0.f : 1.f;
    G.restored = G.sent = false; G.calm = G.there = 0; G.on = true;
    genieDraw();
    SetWindowPos(G.host, hGlass, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    if (!rising && !IsIconic(h)) { DwmFlush(); ShowWindowAsync(h, SW_MINIMIZE); }
    return true;
}
static void genieStep(double t, float dt) {
    if (!IsWindow(G.w)) { genieEnd(); return; }
    if (G.restored) {  // vent til det ekte vinduet er tegnet før stripene fjernes
        // The strips stay until the app has drawn itself, and then fade away over the real window, so nothing jumps.
        // The app moves its window itself, when it gets to it, so check that it has arrived and give it a few frames on the screen first.
        DWORD_PTR x; RECT r;
        bool here = !IsIconic(G.w) && GetWindowRect(G.w, &r) && !(G.park && r.top == G.park);
        if (!here) G.there = 0; else if (!G.there) G.there = t;
        if (!G.calm && ((here && t - G.there > .08 && SendMessageTimeoutW(G.w, WM_NULL, 0, 0, SMTO_ABORTIFHUNG, 4, &x)) || t - G.t0 > 1)) G.calm = t;
        if (G.calm) { genieDraw(); if (t - G.calm > .1) genieEnd(); }
        return;
    }
    float q = dt * 1000 / (G.moved ? C(OPENMS) : C(MS));
    G.tt = G.to > G.tt ? fminf(G.to, G.tt + q) : fmaxf(G.to, G.tt - q);
    genieDraw();
    if (G.tt != G.to) return;
    if (G.to == 1) { genieEnd(); return; }
    if (G.moved) genieHome(); else ShowWindowAsync(G.w, SW_RESTORE);
    SetForegroundWindow(G.w);
    G.restored = true; G.t0 = t;
}
// Minimering fra vinduets egen knapp. Hendelsen kommer utenfra, ingenting lastes inn i programmet.
static void CALLBACK onMinimize(HWINEVENTHOOK, DWORD, HWND h, LONG obj, LONG, DWORD, DWORD) {
    if (obj == OBJID_WINDOW && !G.on) genieStart(h, false);
}
static void applyGenie() {
    if (C(GENIE) && !minHook) minHook = SetWinEventHook(EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZESTART, 0, onMinimize, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    if (!C(GENIE) && minHook) { UnhookWinEvent(minHook); minHook = 0; }
    setMinAnim(C(GENIE) ? 0 : iniInt(L"tilstand", L"animasjon", 1));
}

static void previewRefresh();
static void frontCheck();
static void openWatch(Item& it);

// --- Handlinger -------------------------------------------------------------
static uint32_t dockLook() {  // changes when something in the dock looks different
    uint32_t h = nItems;
    for (int i = 0; i < nItems; i++) {
        bool act = false; for (int j = 0; j < items[i].nw; j++) act |= items[i].win[j] == hFront;
        h = h * 31 + items[i].id * 4 + (items[i].nw > 0) * 2 + act;
    }
    return h;
}
static void rebuild() {
    int before = nItems; uint32_t look = dockLook();
    for (int i = 0; i < nItems; i++) { items[i].had = items[i].nw; items[i].nw = 0; }
    for (int i = 0; i < nKnown; i++) known[i].seen = false;
    EnumWindows(enumWin, 0);
    for (int i = nKnown - 1; i >= 0; i--) if (!known[i].seen) known[i] = known[--nKnown];
    for (int i = nItems - 1; i >= 0; i--) if (!items[i].nw && !items[i].pinned) removeItem(i), before = -1;
    hFront = GetForegroundWindow();
    if (hFront && !findWin(hFront)) { HWND o = GetAncestor(hFront, GA_ROOTOWNER); if (o) hFront = o; }  // a dialog counts as its app
    if (before != nItems) layout();
    if (look != dockLook()) needDraw = true;
    previewRefresh(); frontCheck();
    if (!trayShown) hideTray();  // Utforsker kan vise linjen igjen på egen hånd
}
static void keyCombo(WORD vk) {
    INPUT in[4] = {}; int n = 0;
    auto k = [&](WORD v, bool up) { in[n].type = INPUT_KEYBOARD; in[n].ki.wVk = v; in[n++].ki.dwFlags = up ? KEYEVENTF_KEYUP : 0; };
    k(VK_LWIN, false); if (vk) { k(vk, false); k(vk, true); } k(VK_LWIN, true);
    SendInput(n, in, sizeof(INPUT));
}
static int lookAgain;  // how many more times to look: a new window often gets its title, or is shown, a little after Windows tells about it
static void launch(Item& it) {
    it.bounce = startedT = now(); startedId = it.id;
    needDraw = true;
    openWatch(it); lookAgain = 4;
    SetTimer(hGlass, T_REBUILD, 400, 0);
    static bool com; if (!com) com = SUCCEEDED(CoInitializeEx(0, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));  // stays, a start may finish later
    wchar_t p[MAX_PATH]; lstrcpyW(p, it.launch);
    ShellExecuteW(0, 0, p, 0, 0, SW_SHOWNORMAL);
}
static void activate(HWND h) {
    if (G.on && G.w == h) genieStart(h, G.to == 1);
    else if (IsIconic(h)) { if (!genieStart(h, true)) { ShowWindowAsync(h, SW_RESTORE); SetForegroundWindow(h); } }
    else if (h == GetForegroundWindow()) { if (!genieStart(h, false)) ShowWindowAsync(h, SW_MINIMIZE); }
    else SetForegroundWindow(h);
}
static int hit(int x) {
    int n = entries(), best = -1; float bd = 1e9f;
    for (int i = 0; i < n; i++) {
        float d = fabsf(x - (margin + slotW * (i + .5f) + entry(i).O));
        if (d < bd) bd = d, best = i;
    }
    return best >= 0 && bd < slotW * entry(best).S * .6f ? best : -1;
}
#include "fx.h"
static void crashFx() { genieHome(); veilClear(); glowOff(); }
static int popup(HMENU m) {
    previewClose(true);
    POINT p; GetCursorPos(&p);
    SetForegroundWindow(hGlass);
    menuOpen = true;  // listen må ikke endres mens menyen peker på den
    int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_BOTTOMALIGN | TPM_CENTERALIGN | TPM_NONOTIFY, p.x, scrY - S(6), 0, hGlass, 0);
    menuOpen = false;
    PostMessageW(hGlass, WM_NULL, 0, 0);
    DestroyMenu(m);
    inside = false; needDraw = true;
    return r;
}
static void addWindows(HMENU m, Item& it) {
    for (int j = 0; j < it.nw; j++) { wchar_t t[80] = L""; GetWindowTextW(it.win[j], t, 80); AppendMenuW(m, 0, 100 + j, t[0] ? t : L"Window"); }
}
static void openSettings();
static void showWindowsTray();
static void menuFor(int e) {
    HMENU m = CreatePopupMenu();
    Item* it = e >= 0 && &entry(e) != &startItem ? &entry(e) : 0;
    int idx = it ? (int)(it - items) : -1;
    if (it) {
        addWindows(m, *it);
        if (it->nw) AppendMenuW(m, MF_SEPARATOR, 0, 0);
        AppendMenuW(m, 0, 1, L"Open new window");
        AppendMenuW(m, 0, 2, it->pinned ? L"Unpin from dock" : L"Pin to dock");
        if (idx > 0) AppendMenuW(m, 0, 3, L"Move left");
        if (idx < nItems - 1) AppendMenuW(m, 0, 4, L"Move right");
        if (it->nw) AppendMenuW(m, 0, 5, it->nw > 1 ? L"Close all windows" : L"Close window");
        AppendMenuW(m, MF_SEPARATOR, 0, 0);
    }
    AppendMenuW(m, 0, 6, L"Open Breeze");
    AppendMenuW(m, 0, 7, L"Show Windows taskbar");
    AppendMenuW(m, 0, 8, L"Quit Breeze");
    int c = popup(m);
    if (it && c >= 100 && c - 100 < it->nw) {
        HWND h = it->win[c - 100];
        if (IsIconic(h)) activate(h); else SetForegroundWindow(h);
    } else if (it && c == 1) launch(*it);
    else if (it && c == 2) { IconHead h; wchar_t f[MAX_PATH + 24]; if (it->pinned && iconStamp(*it, h, f)) DeleteFileW(f); it->pinned = !it->pinned; savePins(); PostMessageW(hGlass, WM_REBUILD, 0, 0); }
    else if (it && (c == 3 || c == 4)) {
        int o = idx + (c == 3 ? -1 : 1);
        static Item tmp; tmp = items[idx]; items[idx] = items[o]; items[o] = tmp;
        savePins(); needDraw = true;
    } else if (it && c == 5) for (int j = 0; j < it->nw; j++) PostMessageW(it->win[j], WM_CLOSE, 0, 0);
    else if (c == 6) openSettings();
    else if (c == 7) showWindowsTray();
    else if (c == 8) DestroyWindow(hGlass);
}
static void clickItem(int e, bool fresh) {
    Item& it = entry(e);
    if (&it == &startItem) { keyCombo(0); return; }
    if (!fresh && it.nw > 1 && previewOpen(it)) return;  // several windows: pick one from the live card
    prevMute = e;
    previewClose(false);
    if (fresh || !it.nw) { launch(it); return; }
    if (it.nw == 1) { activate(it.win[0]); return; }
    HMENU m = CreatePopupMenu();
    addWindows(m, it);
    int c = popup(m) - 100;
    if (c >= 0 && c < it.nw) { HWND h = it.win[c]; if (IsIconic(h)) activate(h); else SetForegroundWindow(h); }
}
static void applyVisible() {
    int s = dockVisible() ? SW_SHOWNA : SW_HIDE;
    ShowWindow(hGlass, s);
    if (C(ROUND)) ShowWindow(hRim, s);
    drawSide();  // the clock rests while the dock is hidden, so it is set again here
    needDraw = true;
    fxHide();
}
// Viser den ekte linjen til pekeren har vært borte fra den i tre sekunder.
static void showWindowsTray() {
    trayShown = true; inside = false; trayT = now();
    applyVisible();
    if (HWND t = tray()) { ShowWindowAsync(t, SW_SHOW); SetForegroundWindow(t); }
    SetTimer(hGlass, T_TRAY, 250, 0);
}
// --- Innstillingsvindu: lages når det åpnes, og frigis når det lukkes -------
static const wchar_t* RUN = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static bool autostart() { return RegGetValueW(HKEY_CURRENT_USER, RUN, APP, RRF_RT_REG_SZ, 0, 0, 0) == ERROR_SUCCESS; }
static void setAutostart(bool on) {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN, 0, KEY_SET_VALUE, &k)) return;
    if (on) {
        wchar_t p[MAX_PATH], q[MAX_PATH + 2];
        DWORD n = GetModuleFileNameW(0, p, MAX_PATH);
        if (n && n < MAX_PATH) { wsprintfW(q, L"\"%s\"", p); RegSetValueExW(k, APP, 0, REG_SZ, (BYTE*)q, (lstrlenW(q) + 1) * 2); }
    } else RegDeleteValueW(k, APP);
    RegCloseKey(k);
}
static float setK() { return hSet ? GetDpiForWindow(hSet) / 96.f : 1; }
static bool appsLight() {
    DWORD v = 1, n = sizeof v;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, 0, &v, &n);
    return v != 0;
}
// Skriftene og flaten lages én gang og frigis når vinduet lukkes, så overgangene slipper å vente på dem.
static struct { int px, wt; HFONT f; } fonts[8];
static HDC setDC; static HBITMAP setBmp; static Canvas setCv;
static HFONT uiFont(int px, int weight) {
    for (auto& e : fonts) {
        if (e.f && e.px == px && e.wt == weight) return e.f;
        if (e.f) continue;
        e.px = px; e.wt = weight;
        // Segoe UI Variable følger med Windows 11. Finnes den ikke, velger GDI en annen, og da ber vi om vanlig Segoe UI.
        e.f = CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_NATURAL_QUALITY, 0, L"Segoe UI Variable Text");
        wchar_t got[LF_FACESIZE] = L"";
        HDC dc = GetDC(0); HGDIOBJ o = SelectObject(dc, e.f);
        GetTextFaceW(dc, LF_FACESIZE, got);
        SelectObject(dc, o); ReleaseDC(0, dc);
        if (!same(got, L"Segoe UI Variable Text")) { DeleteObject(e.f); e.f = CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_NATURAL_QUALITY, 0, L"Segoe UI"); }
        return e.f;
    }
    return (HFONT)GetStockObject(DEFAULT_GUI_FONT);
}
static void freeSettings() {
    if (setDC) DeleteDC(setDC);
    if (setBmp) DeleteObject(setBmp);
    setDC = 0; setBmp = 0; setCv = Canvas{0, 0, 0};
    for (auto& e : fonts) { if (e.f) DeleteObject(e.f); e.f = 0; }
}
static void gdiText(void* ctx, const wchar_t* t, float x, float y, float w, float h, float px, int wt, uint32_t rgb, int al, bool wrap) {
    HDC dc = (HDC)ctx;
    HGDIOBJ o = SelectObject(dc, uiFont(iround(px), wt));
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255));
    RECT r = {iround(x), iround(y), iround(x + w), iround(y + h)};
    DrawTextW(dc, t, -1, &r, (al == 2 ? DT_RIGHT : al ? DT_CENTER : DT_LEFT) | DT_NOPREFIX | (wrap ? DT_WORDBREAK : DT_SINGLELINE | DT_VCENTER | DT_NOCLIP));
    SelectObject(dc, o); GdiFlush();
}
static void paintSettings(HWND w) {
    PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps);
    RECT r; GetClientRect(w, &r);
    if (setCv.w != r.right || setCv.h != r.bottom) {
        freeSettings();
        BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), r.right, -r.bottom, 1, 32, BI_RGB}};
        setDC = CreateCompatibleDC(dc);
        setBmp = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void**)&setCv.px, 0, 0);
        if (setDC && setBmp) { SelectObject(setDC, setBmp); setCv.w = r.right; setCv.h = r.bottom; }
    }
    if (setCv.w) {
        Pen p = {setCv, setK(), gdiText, setDC, 1, 0, 0, 0};
        uiPaint(ui, p);
        BitBlt(dc, 0, 0, r.right, r.bottom, setDC, 0, 0, SRCCOPY);
    }
    EndPaint(w, &ps);
}
static void frameColors(HWND w) {
    ui.light = appsLight();
    const Pal& q = ui.light ? palLight : palDark;
    BOOL dark = !ui.light; COLORREF bg = RGB(q.bg >> 16 & 255, q.bg >> 8 & 255, q.bg & 255);
    DwmSetWindowAttribute(w, 20, &dark, sizeof dark);  // mørk tittellinje
    DwmSetWindowAttribute(w, 35, &bg, sizeof bg);      // samme farge som innholdet
    DwmSetWindowAttribute(w, 36, &bg, sizeof bg);      // tittelen står allerede i vinduet
    InvalidateRect(w, 0, FALSE);
}
static void changed(int i) {
    if (i == GENIE) applyGenie();
    else if (i == TINT || i == GLASS || i == WALL || i == WALLA) applyGlass();
    else if (i == EDGE || i == EDGEW) edgeMake();
    else if (i == SWCH) applySwitcher();
    else if (i == SPOT || i == SPOTA || i == GLOW || i == GLOWC) applyFront();
    else if (i == PREV) previewClose(false);
    else if (i == OPEN && !C(OPEN)) openStop();
    else if (i == MAGON || i == MAG || i == ICON || i == START || i == CLOCK || i == RADIUS || i == LIFT || i == ROUND) layout();
    needDraw = true;
}
static void uiResult(int r) {
    if (r == UI_NONE) return;
    if (r == UI_CLOSE) { DestroyWindow(hSet); return; }
    if (r == UI_AUTO) { setAutostart(ui.autorun); ui.autorun = autostart(); }
    if (r == UI_ALL) { applyGenie(); edgeMake(); applySwitcher(); applyFront(); layout(); needDraw = true; }
    if (r >= 0 && r < NSET) changed(r);
    if (r != UI_REDRAW && ui.drag < 0) saveCfg();
    uiBusy = true;
}
static LRESULT CALLBACK setProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    float k = setK(), x = GET_X_LPARAM(lp) / k, y = GET_Y_LPARAM(lp) / k;
    switch (m) {
    case WM_PAINT: paintSettings(w); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_LBUTTONDOWN: SetCapture(w); uiResult(uiDown(ui, x, y)); return 0;
    case WM_MOUSEMOVE: { TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, w, 0}; TrackMouseEvent(&t); uiResult(uiMove(ui, x, y)); return 0; }
    case WM_MOUSELEAVE: if (uiLeave(ui) == UI_REDRAW) uiBusy = true; return 0;
    case WM_MOUSEWHEEL: uiResult(uiScroll(ui, ui.scrTo - GET_WHEEL_DELTA_WPARAM(wp) / 120.f * 90)); return 0;
    case WM_LBUTTONUP: ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: if (ui.drag >= 0) { ui.drag = -1; saveCfg(); uiBusy = true; } return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) { SetCursor(LoadCursorW(0, ui.hot >= 0 ? IDC_HAND : IDC_ARROW)); return TRUE; }
        break;
    case WM_KEYDOWN: {
        int c = wp == VK_TAB ? (GetKeyState(VK_SHIFT) < 0 ? K_PREV : K_NEXT) : wp == VK_DOWN ? K_NEXT : wp == VK_UP ? K_PREV
              : wp == VK_SPACE || wp == VK_RETURN ? K_GO : wp == VK_LEFT ? K_LESS : wp == VK_RIGHT ? K_MORE : wp == VK_ESCAPE ? K_ESC : -1;
        if (c >= 0) uiResult(uiKey(ui, c));
        return 0;
    }
    case WM_SETTINGCHANGE: if (lp && same((const wchar_t*)lp, L"ImmersiveColorSet")) frameColors(w); return 0;
    case WM_DPICHANGED: { RECT* r = (RECT*)lp; SetWindowPos(w, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); InvalidateRect(w, 0, FALSE); return 0; }
    case WM_CLOSE: DestroyWindow(w); return 0;
    case WM_DESTROY: saveCfg(); hSet = 0; uiBusy = false; freeSettings(); if (!quitting) SetTimer(hGlass, T_TRIM, 1500, 0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}
static void openSettings() {
    if (hSet) { SetForegroundWindow(hSet); return; }
    RECT r = {0, 0, S(UIW), S(UIH)};
    DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRectExForDpi(&r, st, 0, 0, dpi);
    int cw = r.right - r.left, ch = r.bottom - r.top, y0 = scrY - ch - S(24);
    ui = Ui{}; ui.hot = ui.drag = -1; ui.autorun = autostart();
    readCalm(); ui.calm = calmSys;
    uiStep(ui, 0); uiBusy = true;
    hSet = CreateWindowExW(0, APP L"Valg", APP, st, scrX + (scrW - cw) / 2, y0 < 0 ? 0 : y0, cw, ch, 0, 0, hInst, 0);
    if (!hSet) return;
    frameColors(hSet);
    ShowWindow(hSet, SW_SHOW);
    SetForegroundWindow(hSet);
}

// --- Vindusprosedyrer -------------------------------------------------------
static bool pointerInBar() {
    POINT p; GetCursorPos(&p);
    HWND w = WindowFromPoint(p);
    return w == hGlass || w == hIcons || w == hSide;
}
static void hover(HWND w, bool& flag, int screenX) {
    if (!flag) { TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, w}; flag = TrackMouseEvent(&t); }
    mouseX = (float)screenX - (scrX + (scrW - winW) / 2);
    inside = true;
    if (C(MAGON) || hit((int)mouseX) != hotIcon) needDraw = true;
    if (C(EDGE)) fxWake();
    if (w != hSide) previewHover(); else previewLeave();
}
static void unhover(bool& flag) { flag = false; if (!pointerInBar()) { inside = false; previewLeave(); if (C(EDGE)) fxWake(); } needDraw = true; }
static void readTheme() {
    DWORD v = 0, n = sizeof v;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"SystemUsesLightTheme", RRF_RT_REG_DWORD, 0, &v, &n);
    light = v != 0;
}
static LRESULT CALLBACK iconProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    int x = GET_X_LPARAM(lp);
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_MOUSEMOVE: { POINT p; GetCursorPos(&p); hover(w, trackIcons, p.x); return 0; }
    case WM_MOUSELEAVE: unhover(trackIcons); return 0;
    case WM_LBUTTONUP: { int e = hit(x); if (e >= 0) clickItem(e, GetKeyState(VK_SHIFT) < 0); return 0; }
    case WM_MBUTTONUP: { int e = hit(x); if (e >= 0) clickItem(e, true); return 0; }
    case WM_RBUTTONUP: menuFor(hit(x)); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}
static LRESULT CALLBACK sideProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_MOUSEMOVE: { POINT p; GetCursorPos(&p); hover(w, trackSide, p.x); return 0; }
    case WM_MOUSELEAVE: unhover(trackSide); return 0;
    case WM_LBUTTONUP: {
        int x = GET_X_LPARAM(lp);
        if (x < S(32)) showWindowsTray(); else keyCombo(x < S(70) ? 'A' : 'N');
        return 0;
    }
    case WM_RBUTTONUP: menuFor(-1); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}
static void queueRebuild(int ms) { SetTimer(hGlass, T_REBUILD, ms, 0); }
static HWINEVENTHOOK cloakHook;  // Store apps start hidden, and so are windows on other desktops. Windows tells when that changes.
static void CALLBACK onCloak(HWINEVENTHOOK, DWORD, HWND h, LONG obj, LONG child, DWORD, DWORD) { if (h && obj == OBJID_WINDOW && !child && GetAncestor(h, GA_ROOT) == h) queueRebuild(60); }
static LRESULT CALLBACK glassProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == msgShell && msgShell) {
        int c = wp & 0x7fff;
        bool fresh = lp && !findWin((HWND)lp);
        if (c == HSHELL_REDRAW) { if (fresh && isAppWindow((HWND)lp)) queueRebuild(60); return 0; }  // a new title matters only for a window that is missing
        if (c == HSHELL_WINDOWCREATED || (c == HSHELL_WINDOWACTIVATED && fresh)) lookAgain = 3;
        if (c == HSHELL_WINDOWCREATED || c == HSHELL_WINDOWDESTROYED || c == HSHELL_WINDOWACTIVATED || c == HSHELL_WINDOWREPLACED) queueRebuild(60);
        return 0;
    }
    if (m == msgOpen && msgOpen) { openSettings(); return 0; }
    if (m == msgTaskbar && msgTaskbar) { SetTimer(w, T_REHIDE, 1500, 0); return 0; }  // Utforsker startet på nytt
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_MOUSEMOVE: { POINT p; GetCursorPos(&p); hover(w, trackGlass, p.x); return 0; }
    case WM_MOUSELEAVE: unhover(trackGlass); return 0;
    case WM_RBUTTONUP: menuFor(-1); return 0;
    case WM_REBUILD: rebuild(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps); FillRect(dc, &ps.rcPaint, (HBRUSH)GetStockObject(BLACK_BRUSH)); EndPaint(w, &ps); return 0; }
    case WM_APPBAR:
        if (wp == ABN_FULLSCREENAPP) { fullscreen = lp != 0; applyVisible(); }
        if (wp == ABN_POSCHANGED) layout();
        return 0;
    case WM_TIMER:
        if (wp == T_REBUILD && !menuOpen) { KillTimer(w, wp); rebuild(); if (lookAgain > 0) queueRebuild(lookAgain-- > 2 ? 500 : 1800); }
        if (wp == T_CLOCK) { drawSide(C(ROLL) && !calmSys && dockVisible()); if (C(WALL) && readWallpaper(false)) applyGlass(); }
        if (wp == T_PREV) previewTimer();
        if (wp == T_OPEN) openStop();
        if (wp == T_GROW) openGrow();
        if (wp == T_WALL) {  // Windows tells about a new wallpaper before the picture is in place, so it is read a few times
            bool now = readWallpaper(true);
            if (now) { applyGlass(); if (C(GLOWC) == 2) applyFront(); }
            if (now || ++wallTries >= 6) KillTimer(w, wp);
        }
        if (wp == T_TRIM) { KillTimer(w, wp); HeapCompact(GetProcessHeap(), 0); SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); }  // what only starting up needed is handed back
        if (wp == T_REHIDE && !menuOpen) {
            KillTimer(w, wp);
            APPBARDATA d = {sizeof d}; d.hWnd = w; d.uCallbackMessage = WM_APPBAR;
            SHAppBarMessage(ABM_NEW, &d); RegisterShellHookWindow(w);
            takeOver(); layout(); rebuild();
        }
        if (wp == T_TRAY) {
            POINT p; GetCursorPos(&p); RECT r = {}; HWND t = tray();
            if (t) GetWindowRect(t, &r);
            HWND under = GetAncestor(WindowFromPoint(p), GA_ROOT);
            if (PtInRect(&r, p) || under == t) trayT = now();
            if (now() - trayT > 3) { KillTimer(w, wp); trayShown = false; hideTray(); applyVisible(); queueRebuild(60); }
        }
        return 0;
    case WM_NEWWIN: newWindow((HWND)wp, (DWORD)lp); return 0;
    case WM_SWITCH: if (C(SWCH)) switchKey((int)wp); return 0;
    case WM_DISPLAYCHANGE: case WM_DPICHANGED: layout(); fxLook(); frontChanged(); return 0;
    case WM_SETTINGCHANGE:
        if (lp && same((const wchar_t*)lp, L"ImmersiveColorSet")) { readTheme(); fxLook(); drawRim(); drawSide(); needDraw = true; }
        if (wp == SPI_SETDESKWALLPAPER && (C(WALL) || (C(GLOW) && C(GLOWC) == 2))) { wallTries = 0; SetTimer(w, T_WALL, 400, 0); }
        else if (wp == SPI_SETDESKWALLPAPER) wallKnown = false;
        if (wp == SPI_SETCLIENTAREAANIMATION) readCalm();
        return 0;
    case WM_ENDSESSION: if (wp) giveBack(); return 0;
    case WM_DESTROY: {
        quitting = true;
        if (hSet) DestroyWindow(hSet); else saveCfg();
        genieEnd();
        fxStop();
        if (minHook) UnhookWinEvent(minHook);
        if (cloakHook) UnhookWinEvent(cloakHook);
        DeregisterShellHookWindow(w);
        APPBARDATA d = {sizeof d}; d.hWnd = w;
        SHAppBarMessage(ABM_REMOVE, &d);
        giveBack();
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(w, m, wp, lp);
}
static HWND makeWindow(const wchar_t* cls, WNDPROC p, DWORD ex, HWND owner) {
    WNDCLASSW c = {}; c.lpfnWndProc = p; c.hInstance = hInst; c.lpszClassName = cls; c.hCursor = LoadCursorW(0, IDC_ARROW);
    RegisterClassW(&c);
    return CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE | ex, cls, 0, WS_POPUP, 0, 0, 1, 1, owner, 0, hInst, 0);
}

static int run(HINSTANCE hi, const wchar_t* cmd) {
    hInst = hi;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    msgOpen = RegisterWindowMessageW(APP L"Innstillinger");
    CreateMutexW(0, TRUE, APP L"Kjorer");
    bool running = GetLastError() == ERROR_ALREADY_EXISTS;
    if (HWND o = FindWindowW(L"Glassdokk", 0)) {  // den gamle må gi fra seg oppgavelinjen først
        SendMessageTimeoutW(o, WM_CLOSE, 0, 0, SMTO_ABORTIFHUNG, 3000, 0);
    }
    loadCfg();
    if (RegGetValueW(HKEY_CURRENT_USER, RUN, L"Glassdokk", RRF_RT_REG_SZ, 0, 0, 0) == ERROR_SUCCESS) {
        HKEY k;
        if (!RegOpenKeyExW(HKEY_CURRENT_USER, RUN, 0, KEY_SET_VALUE, &k)) { RegDeleteValueW(k, L"Glassdokk"); RegCloseKey(k); }
        setAutostart(true);
    }
    for (const wchar_t* c = cmd; *c; c++) if (*c == '-' && c[1] == '-' && c[2] == 'g') {  // --gjenopprett
        if (HWND o = FindWindowW(APP, 0)) SendMessageTimeoutW(o, WM_CLOSE, 0, 0, SMTO_ABORTIFHUNG, 2000, 0);
        iniSet(L"tilstand", L"aktiv", 1);
        giveBack();
        return 0;
    }
    if (running) { if (HWND o = FindWindowW(APP, 0)) { DWORD pid; GetWindowThreadProcessId(o, &pid); AllowSetForegroundWindow(pid); PostMessageW(o, msgOpen, 0, 0); } return 0; }
    SetUnhandledExceptionFilter(onCrash);
    LARGE_INTEGER f; QueryPerformanceFrequency(&f); qpf = 1.0 / f.QuadPart;
    memDC = CreateCompatibleDC(0);
    startItem.S = 1;
    readTheme();

    WNDCLASSW c = {}; c.lpfnWndProc = DefWindowProcW; c.hInstance = hi; c.lpszClassName = APP L"Flate"; c.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassW(&c);
    c.lpfnWndProc = deckProc; c.lpszClassName = APP L"Kort"; c.hbrBackground = 0; c.hCursor = LoadCursorW(0, IDC_ARROW);
    RegisterClassW(&c);
    c.lpfnWndProc = setProc; c.lpszClassName = APP L"Valg"; c.hbrBackground = GetSysColorBrush(COLOR_WINDOW); c.hCursor = LoadCursorW(0, IDC_ARROW); c.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    RegisterClassW(&c);
    hGlass = makeWindow(APP, glassProc, WS_EX_NOREDIRECTIONBITMAP, 0);  // Windows draws the glass, so it needs no picture in memory
    hIcons = makeWindow(APP L"Ikoner", iconProc, WS_EX_LAYERED, hGlass);
    hSide = makeWindow(APP L"Side", sideProc, WS_EX_LAYERED, hGlass);
    hRim = makeWindow(APP L"Kant", DefWindowProcW, WS_EX_LAYERED | WS_EX_TRANSPARENT, hGlass);
    if (!hGlass || !hIcons || !hSide || !hRim) return 1;

    dpi = GetDpiForWindow(hGlass);
    iconSrc = S((float)C(ICON) * magNow());
    drawStart();
    takeOver();
    APPBARDATA d = {sizeof d}; d.hWnd = hGlass; d.uCallbackMessage = WM_APPBAR;
    SHAppBarMessage(ABM_NEW, &d);
    msgTaskbar = RegisterWindowMessageW(L"TaskbarCreated");
    msgShell = RegisterWindowMessageW(L"SHELLHOOK");
    RegisterShellHookWindow(hGlass);
    cloakHook = SetWinEventHook(EVENT_OBJECT_CLOAKED, EVENT_OBJECT_UNCLOAKED, 0, onCloak, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    loadPins();
    applyGenie();
    rebuild();
    layout();
    fxStart();
    SetTimer(hGlass, T_TRIM, 4000, 0);

    // Sover i GetMessage når ingenting beveger seg. Ellers ett bilde per skjermoppdatering.
    MSG m;
    bool moving = false, ran = false;
    for (;;) {
        bool busy = moving || needDraw || G.on || uiBusy || fxBusy;
        while (busy ? PeekMessageW(&m, 0, 0, 0, PM_REMOVE) : GetMessageW(&m, 0, 0, 0) > 0) {
            if (m.message == WM_QUIT) goto done;
            TranslateMessage(&m); DispatchMessageW(&m);
            if (needDraw || G.on || uiBusy || fxBusy) busy = true;
        }
        if (!busy || quitting) break;
        double t = now();
        float dt = ran ? (float)clampf((float)(t - lastT), 0, .05f) : 1 / 60.f;
        lastT = t;
        bool dock = moving || needDraw;
        needDraw = false;
        if (G.on) genieStep(t, dt);
        if (dock) moving = stepDock(t, dt);
        if (uiBusy) { uiBusy = hSet && uiStep(ui, dt); if (hSet) { InvalidateRect(hSet, 0, FALSE); UpdateWindow(hSet); } }
        if (fxBusy) { fxBusy = false; if (stepFx(t, dt)) fxBusy = true; }
        ran = moving || G.on || uiBusy || fxBusy;
        if (ran) if (FAILED(DwmFlush())) Sleep(8);
    }
done:
    return 0;
}

// Windows starts here. The C runtime's own start-up is left out, since nothing in Breeze needs it.
extern "C" void WINAPI start() {
    const wchar_t* c = GetCommandLineW(); bool quoted = *c == '"';
    if (quoted) c++;
    while (*c && (quoted ? *c != '"' : *c != ' ')) c++;
    ExitProcess(run(GetModuleHandleW(0), c));
}
