// 67 Keyboard - while ON, every character you type comes out as 6, then 7, then 6...
// It never stores, logs or sends what you press: it only checks "is this a typing key?" and swaps it.
#include "panel.h"
HWND hw; double dpi = 1; bool on = true, space = false; int n = 0; HHOOK hk; bool eaten[256]; RectF rT, rS;
bool typing(DWORD v) { return (v >= '0' && v <= '9') || (v >= 'A' && v <= 'Z') || (v >= VK_NUMPAD0 && v <= VK_DIVIDE) || (v >= VK_OEM_1 && v <= VK_OEM_3) || (v >= VK_OEM_4 && v <= VK_OEM_8) || v == VK_OEM_102 || (space && v == VK_SPACE); }
bool down(int v) { return GetAsyncKeyState(v) & 0x8000; }
LRESULT CALLBACK Hook(int c, WPARAM w, LPARAM l) {
  if (c == HC_ACTION) { auto *k = (KBDLLHOOKSTRUCT *)l; DWORD v = k->vkCode & 255; bool up = w == WM_KEYUP || w == WM_SYSKEYUP;
    if (!(k->flags & LLKHF_INJECTED)) {
      if (!up && v == VK_BACK && down(VK_CONTROL) && down(VK_SHIFT)) { if (!eaten[v]) PostMessage(hw, WM_APP + 1, 0, 0); eaten[v] = true; return 1; }
      if (up && eaten[v]) { eaten[v] = false; return 1; }
      bool altgr = down(VK_RMENU) && down(VK_LCONTROL), cmd = !altgr && (down(VK_CONTROL) || down(VK_MENU) || down(VK_LWIN) || down(VK_RWIN));   // shortcuts still work
      if (on && !up && !cmd && typing(v)) { eaten[v] = true; PostMessage(hw, WM_APP, 0, 0); return 1; }
    } }
  return CallNextHookEx(hk, c, w, l);
}
void draw(Graphics &g, float w, float h) {
  text(g, on ? L"Your keyboard is 67" : L"Your keyboard is normal", RectF(S(22), S(18), w - S(120), S(30)), 19, C(0xFFFFFF), 0, true);
  text(g, on ? L"Everything you type comes out as 6 7 6 7." : L"Switch it on to start.", RectF(S(22), S(48), w - S(40), S(24)), 13, C(0xB4B8C2));
  rT = RectF(w - S(86), S(20), S(62), S(32)); toggle(g, rT, on, C(0x7C6BFF));
  box(g, RectF(S(24), S(88), w - S(48), S(76)), 10, C(0x2A2C33)); text(g, n % 2 ? L"7" : L"6", RectF(S(24), S(88), S(84), S(76)), 44, on ? C(0xFFD23F) : C(0x70747E), 1, true); text(g, L"comes out next", RectF(S(104), S(98), S(200), S(26)), 14, C(0xE6E8EC)); text(g, std::to_wstring(n) + (n == 1 ? L" key turned" : L" keys turned"), RectF(S(104), S(124), S(220), S(26)), 13, C(0xA0A4AE));
  rS = RectF(S(24), S(180), S(42), S(24)); toggle(g, rS, space, C(0x7C6BFF)); text(g, L"Space bar too", RectF(S(74), S(178), S(220), S(28)), 14, C(0xE6E8EC));
  text(g, L"Ctrl + Shift + Backspace turns it on or off from anywhere. Closing this window puts your keyboard back to normal.", RectF(S(22), S(214), w - S(44), S(60)), 12.5, C(0xA0A4AE));
}
LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_APP: { INPUT i[2] = {}; for (auto &x : i) { x.type = INPUT_KEYBOARD; x.ki.wScan = n % 2 ? L'7' : L'6'; x.ki.dwFlags = KEYEVENTF_UNICODE; } i[1].ki.dwFlags |= KEYEVENTF_KEYUP; SendInput(2, i, sizeof(INPUT)); n++; InvalidateRect(h, 0, 0); return 0; }
    case WM_APP + 1: on = !on; if (on) n = 0; InvalidateRect(h, 0, 0); return 0;
    case WM_LBUTTONDOWN: if (in(rT, l)) { on = !on; if (on) n = 0; } if (in(rS, l)) space = !space; InvalidateRect(h, 0, 0); return 0;
    case WM_ERASEBKGND: return 1; case WM_PAINT: paintBuffered(h, draw); return 0;
    case WM_DPICHANGED: { dpi = LOWORD(w) / 96.0; RECT *r = (RECT *)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER); return 0; }
    case WM_DESTROY: UnhookWindowsHookEx(hk); PostQuitMessage(0); return 0;
  } return DefWindowProcW(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int show) {
  ULONG_PTR t; GdiplusStartupInput si; GdiplusStartup(&t, &si, 0); if (!makePanel(hi, Proc, L"Keyboard67", L"67 Keyboard", 380, 288)) return 0;
  hk = SetWindowsHookExW(WH_KEYBOARD_LL, Hook, hi, 0); if (!hk) { MessageBoxW(0, L"Windows didn't allow the keyboard hook.", L"67 Keyboard", MB_ICONERROR); return 1; }
  ShowWindow(hw, show); MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0;
}
