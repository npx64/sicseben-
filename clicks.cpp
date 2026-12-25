// 67 Clicks - left click pops up a manga-style 6, the next click a 7, and so on.
// Font: uses CC Wild Words if it is installed or its .ttf/.otf sits next to this exe; otherwise a built-in lookalike.
#include "panel.h"
#include <list>
HWND hw; double dpi = 1; bool on = true; int n = 0, size_ = 1; HHOOK hk; RectF rT, rZ[3]; W face = L"Digits67"; bool real = false;
struct Pop { HWND w; POINT p; ULONGLONG t; int d; float rot, drift; }; std::list<Pop> pops;
const int SZ[] = {60, 96, 150}; const int LIFE = 750;
std::vector<W> fams; W norm(const W &s) { W o; for (wchar_t c : s) if (iswalpha(c)) o += towlower(c); return o; }
int CALLBACK En(const LOGFONTW *l, const TEXTMETRICW *, DWORD, LPARAM) { if (l->lfFaceName[0] != L'@') fams.push_back(l->lfFaceName); return 1; }
std::vector<W> families() { fams.clear(); LOGFONTW l = {}; l.lfCharSet = DEFAULT_CHARSET; HDC d = GetDC(0); EnumFontFamiliesExW(d, &l, (FONTENUMPROCW)En, 0, 0); ReleaseDC(0, d); std::sort(fams.begin(), fams.end()); fams.erase(std::unique(fams.begin(), fams.end()), fams.end()); return fams; }
void findFont(HINSTANCE hi) {
  HRSRC r = FindResourceW(hi, MAKEINTRESOURCEW(2), RT_RCDATA); DWORD c; AddFontMemResourceEx(LockResource(LoadResource(hi, r)), SizeofResource(hi, r), 0, &c);
  auto before = families(); wchar_t p[MAX_PATH]; GetModuleFileNameW(0, p, MAX_PATH); W dir = p; dir = dir.substr(0, dir.find_last_of(L'\\') + 1); int added = 0;
  for (auto e : {L"*.ttf", L"*.otf"}) { WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((dir + e).c_str(), &f); if (h != INVALID_HANDLE_VALUE) { do added += AddFontResourceExW((dir + f.cFileName).c_str(), FR_PRIVATE, 0); while (FindNextFileW(h, &f)); FindClose(h); } }
  auto after = families(); W best; for (auto &x : after) if (norm(x).find(L"wildwords") != W::npos && (best.empty() || x.size() < best.size())) best = x;
  if (best.empty() && added) for (auto &x : after) if (!std::binary_search(before.begin(), before.end(), x)) { best = x; break; }
  if (!best.empty()) { face = best; real = true; }
}
void glyph(int d, float px, GraphicsPath &out) {                 // outline through GDI, so .otf fonts work too; centred on 0,0
  HDC dc = CreateCompatibleDC(0); HFONT f = CreateFontW(-400, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, face.c_str()); HGDIOBJ o = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT);
  BeginPath(dc); TextOutW(dc, 200, 200, d ? L"7" : L"6", 1); EndPath(dc); int c = GetPath(dc, 0, 0, 0); if (c > 0) { std::vector<POINT> p(c); std::vector<BYTE> t(c); GetPath(dc, p.data(), t.data(), c); size_t i = 0;
    auto P = [&](size_t k) { return PointF((REAL)p[k].x, (REAL)p[k].y); }; PointF cur; while (i < p.size()) { BYTE k = t[i] & ~PT_CLOSEFIGURE; size_t e = i; if (k == PT_MOVETO) { out.StartFigure(); cur = P(i); } else if (k == PT_LINETO) { out.AddLine(cur, P(i)); cur = P(i); } else if (k == PT_BEZIERTO && i + 2 < p.size()) { out.AddBezier(cur, P(i), P(i + 1), P(i + 2)); cur = P(i + 2); e = i + 2; } if (t[e] & PT_CLOSEFIGURE) out.CloseFigure(); i = e + 1; } }
  SelectObject(dc, o); DeleteObject(f); DeleteDC(dc); RectF b; out.GetBounds(&b); if (b.Height <= 0) return; float s = px / b.Height; Matrix m; m.Scale(s, s); m.Translate(-b.X - b.Width / 2, -b.Y - b.Height / 2); out.Transform(&m); out.SetFillMode(FillModeWinding);
}
void ink(Graphics &g, int d, float px) { GraphicsPath p; glyph(d, px, p); Pen w(Color(255, 255, 255, 255), px * .17f); w.SetLineJoin(LineJoinRound); SolidBrush k(Color(255, 0, 0, 0)); g.DrawPath(&w, &p); g.FillPath(&k, &p); }
double scaleFor(POINT p) { HMONITOR m = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST); static UINT(WINAPI * f)(HMONITOR, int, UINT *, UINT *) = (UINT(WINAPI *)(HMONITOR, int, UINT *, UINT *))(void *)GetProcAddress(LoadLibraryW(L"shcore.dll"), "GetDpiForMonitor"); UINT x = 96, y; if (f) f(m, 0, &x, &y); return x / 96.0; }
void step(Pop &q, ULONGLONG now) {
  double t = min(1.0, (now - q.t) / (double)LIFE), a = t < .55 ? 1 : 1 - (t - .55) / .45, u = min(1.0, t / .2) - 1, sc = 1 + 2.7 * u * u * u + 1.7 * u * u; if (sc < .05) sc = .05;
  double k = scaleFor(q.p); float px = float(SZ[size_] * k); int side = int(px * 2.1); float up = float((1 - pow(1 - t, 3)) * px * .55);
  BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), side, -side, 1, 32, BI_RGB}}; void *bits; HDC s = GetDC(0), m = CreateCompatibleDC(s); HBITMAP b = CreateDIBSection(s, &bi, 0, &bits, 0, 0); HGDIOBJ o = SelectObject(m, b);
  { Bitmap bm(side, side, side * 4, PixelFormat32bppPARGB, (BYTE *)bits); Graphics g(&bm); g.SetSmoothingMode(SmoothingModeAntiAlias); g.Clear(Color(0, 0, 0, 0)); g.TranslateTransform(side / 2.f, side / 2.f); g.RotateTransform(q.rot); g.ScaleTransform((REAL)sc, (REAL)sc); ink(g, q.d, px); }
  GdiFlush(); POINT at = {LONG(q.p.x - side / 2 + q.drift * px * t), LONG(q.p.y - side / 2 - px * .55 - up)}, z = {0, 0}; SIZE sz = {side, side}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, BYTE(max(0.0, a) * 255), AC_SRC_ALPHA}; UpdateLayeredWindow(q.w, s, &at, &sz, m, &z, 0, &bf, ULW_ALPHA); SelectObject(m, o); DeleteObject(b); DeleteDC(m); ReleaseDC(0, s);
}
LRESULT CALLBACK Hook(int c, WPARAM w, LPARAM l) { if (c == HC_ACTION && w == WM_LBUTTONDOWN && on) { auto *k = (MSLLHOOKSTRUCT *)l; PostMessage(hw, WM_APP, (WPARAM)k->pt.x, (LPARAM)k->pt.y); } return CallNextHookEx(hk, c, w, l); }
void pop(POINT p) {
  if (pops.size() >= 24) { DestroyWindow(pops.front().w); pops.pop_front(); }
  HWND w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"Pop67", L"", WS_POPUP, p.x, p.y, 1, 1, 0, 0, 0, 0); Pop q = {w, p, GetTickCount64(), n % 2, float(rand() % 25 - 12), (rand() % 100 - 50) / 140.f}; n++; pops.push_back(q); step(pops.back(), q.t); ShowWindow(w, SW_SHOWNOACTIVATE); SetTimer(hw, 1, 15, 0); InvalidateRect(hw, 0, 0);
}
void draw(Graphics &g, float w, float h) {
  text(g, on ? L"Clicks are 67" : L"Clicks are normal", RectF(S(22), S(18), w - S(120), S(30)), 19, C(0xFFFFFF), 0, true); text(g, on ? L"Left click anywhere to see it." : L"Switch it on to start.", RectF(S(22), S(48), w - S(40), S(24)), 13, C(0xB4B8C2)); rT = RectF(w - S(86), S(20), S(62), S(32)); toggle(g, rT, on, C(0xE8A400));
  RectF b(S(24), S(88), w - S(48), S(96)); box(g, b, 10, C(0xFFD23F)); auto st = g.Save(); g.TranslateTransform(S(72), b.Y + b.Height / 2); g.RotateTransform(-6); ink(g, 0, S(54)); g.Restore(st); st = g.Save(); g.TranslateTransform(S(124), b.Y + b.Height / 2 - S(3)); g.RotateTransform(7); ink(g, 1, S(54)); g.Restore(st);
  text(g, real ? face : W(L"Built-in manga font"), RectF(S(162), b.Y + S(22), w - S(194), S(26)), 15, C(0x241C00), 0, true); text(g, std::to_wstring(n) + (n == 1 ? L" click so far" : L" clicks so far"), RectF(S(162), b.Y + S(47), S(190), S(24)), 13, C(0x4A3C00));
  text(g, L"Size", RectF(S(22), S(200), S(60), S(32)), 14, C(0xE6E8EC)); const wchar_t *z[] = {L"Small", L"Medium", L"Huge"}; for (int i = 0; i < 3; i++) { rZ[i] = RectF(S(76 + i * 92), S(200), S(86), S(32)); box(g, rZ[i], 7, size_ == i ? C(0xFFD23F) : C(0x33353D)); text(g, z[i], rZ[i], 13, size_ == i ? C(0x241C00) : C(0xE6E8EC), 1); }
  text(g, real ? L"Closing this window stops it." : L"Got CC Wild Words? Install it, or put the font file next to this program, then open it again. Closing this window stops it.", RectF(S(22), S(242), w - S(44), S(60)), 12.5, C(0xA0A4AE));
}
LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_APP: pop({(LONG)w, (LONG)l}); return 0;
    case WM_TIMER: { auto now = GetTickCount64(); for (auto i = pops.begin(); i != pops.end();) if (now - i->t >= (ULONGLONG)LIFE) { DestroyWindow(i->w); i = pops.erase(i); } else step(*i++, now); if (pops.empty()) KillTimer(h, 1); return 0; }
    case WM_LBUTTONDOWN: if (in(rT, l)) on = !on; for (int i = 0; i < 3; i++) if (in(rZ[i], l)) size_ = i; InvalidateRect(h, 0, 0); return 0;
    case WM_ERASEBKGND: return 1; case WM_PAINT: paintBuffered(h, draw); return 0;
    case WM_DPICHANGED: { dpi = LOWORD(w) / 96.0; RECT *r = (RECT *)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER); return 0; }
    case WM_DESTROY: UnhookWindowsHookEx(hk); PostQuitMessage(0); return 0;
  } return DefWindowProcW(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int show) {
  ULONG_PTR t; GdiplusStartupInput si; GdiplusStartup(&t, &si, 0); srand(GetTickCount()); findFont(hi); if (!makePanel(hi, Proc, L"Clicks67", L"67 Clicks", 380, 314)) return 0;
  WNDCLASSW c = {}; c.lpfnWndProc = DefWindowProcW; c.hInstance = hi; c.lpszClassName = L"Pop67"; RegisterClassW(&c); hk = SetWindowsHookExW(WH_MOUSE_LL, Hook, hi, 0); if (!hk) { MessageBoxW(0, L"Windows didn't allow the mouse hook.", L"67 Clicks", MB_ICONERROR); return 1; }
  ShowWindow(hw, show); MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0;
}
