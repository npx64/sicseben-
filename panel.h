// Shared look for the two little control windows (67 Keyboard, 67 Clicks).
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <objidl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <string>
#include <vector>
#include <cmath>
using namespace Gdiplus; typedef std::wstring W;
extern HWND hw; extern double dpi;
inline float S(double v) { return float(v * dpi); }
inline Color C(DWORD v, int a = 255) { return Color(a, v >> 16 & 255, v >> 8 & 255, v & 255); }
inline void text(Graphics &g, const W &s, RectF r, double px, Color c, int al = 0, bool bold = false) { static FontFamily a(L"Segoe UI"), b(L"Segoe UI Semibold"); FontFamily *f = bold && b.IsAvailable() ? &b : &a; if (!f->IsAvailable()) f = (FontFamily *)FontFamily::GenericSansSerif(); Font n(f, S(px), bold && f == &a ? FontStyleBold : FontStyleRegular, UnitPixel); StringFormat q; q.SetAlignment(al ? StringAlignmentCenter : StringAlignmentNear); q.SetLineAlignment(StringAlignmentCenter); SolidBrush br(c); g.DrawString(s.c_str(), -1, &n, r, &q, &br); }
inline void box(Graphics &g, RectF r, double rad, Color c) { float d = S(rad * 2); GraphicsPath p; p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90); p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90); p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90); p.CloseFigure(); SolidBrush b(c); g.FillPath(&b, &p); }
inline void toggle(Graphics &g, RectF r, bool on, Color c) { box(g, r, r.Height / dpi / 2 - .01, on ? c : C(0x55585F)); float d = r.Height - S(8); SolidBrush b(Color(255, 255, 255, 255)); g.FillEllipse(&b, on ? r.GetRight() - d - S(4) : r.X + S(4), r.Y + S(4), d, d); }
inline void paintBuffered(HWND h, void (*draw)(Graphics &, float, float)) { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r); HDC m = CreateCompatibleDC(dc); HBITMAP b = CreateCompatibleBitmap(dc, max(1L, r.right), max(1L, r.bottom)), o = (HBITMAP)SelectObject(m, b); { Graphics g(m); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit); g.Clear(C(0x1E1F24)); draw(g, (float)r.right, (float)r.bottom); } BitBlt(dc, 0, 0, r.right, r.bottom, m, 0, 0, SRCCOPY); SelectObject(m, o); DeleteObject(b); DeleteDC(m); EndPaint(h, &ps); }
inline bool in(RectF r, LPARAM l) { return r.Contains((REAL)GET_X_LPARAM(l), (REAL)GET_Y_LPARAM(l)); }
inline HWND makePanel(HINSTANCE hi, WNDPROC pr, const wchar_t *cls, const wchar_t *title, int w, int h) {
  HWND old = FindWindowW(cls, 0); if (old) { ShowWindow(old, SW_RESTORE); SetForegroundWindow(old); return 0; }
  HICON ic = LoadIconW(hi, MAKEINTRESOURCEW(1)); WNDCLASSEXW c = {sizeof c, 0, pr, 0, 0, hi, ic, LoadCursorW(0, IDC_ARROW), 0, 0, cls, ic}; RegisterClassExW(&c); dpi = GetDpiForSystem() / 96.0; DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  hw = CreateWindowExW(0, cls, title, st, CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, 0, 0, hi, 0); dpi = GetDpiForWindow(hw) / 96.0; if (dpi <= 0) dpi = 1; RECT r = {0, 0, (LONG)S(w), (LONG)S(h)}; AdjustWindowRectExForDpi(&r, st, 0, 0, UINT(dpi * 96)); SetWindowPos(hw, 0, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);
  BOOL d = 1; DwmSetWindowAttribute(hw, 20, &d, 4); COLORREF cr = RGB(0x1E, 0x1F, 0x24); DwmSetWindowAttribute(hw, 35, &cr, 4); return hw;
}
