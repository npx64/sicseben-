// Terminal 67 - giant rainbow 6 and 7 for Command Prompt / Windows Terminal.
// Keys: SPACE next mode, C next colours, Up/Down speed, P pause, Q or Esc quit.
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <conio.h>
#endif
using namespace std;
const char *SIX[] = {"  #######  ", " ######### ", "####   ####", "###     ###", "###        ", "###        ", "########## ", "###########", "####    ###", "###     ###", "###     ###", "####   ####", " ######### ", "  #######  "};
const char *SEV[] = {"###########", "###########", "###########", "###     ###", "       ####", "       ### ", "      #### ", "      ###  ", "     ####  ", "     ###   ", "    ####   ", "    ###    ", "    ###    ", "    ###    "};
const int GH = 14, GW = 11; const char *MODES[] = {"SIX SEVEN", "WAVE", "RAIN", "BOUNCE"}; const char *PALS[] = {"rainbow", "fire", "ice", "matrix"};
struct Cell { char ch = ' '; int c = -1; bool block = false; };      // block = solid cell
int Wd = 120, Ht = 30; vector<Cell> scr;
void put(int x, int y, char ch, int c, bool b = false) { if (x >= 0 && y >= 0 && x < Wd && y < Ht) scr[y * Wd + x] = {ch, c, b}; }
void say(int x, int y, const string &s, int c) { for (size_t i = 0; i < s.size(); i++) put(x + (int)i, y, s[i], c); }
int hsv(double h, double s, double v) { h -= floor(h); double k[3]; for (int i = 0; i < 3; i++) { double q = fabs(fmod(h * 6 + (i == 0 ? 0 : i == 1 ? 4 : 2), 6) - 3) - 1; k[i] = v * (1 - s + s * min(1.0, max(0.0, q))); } return int(k[0] * 255) << 16 | int(k[1] * 255) << 8 | int(k[2] * 255); }
int col(int pal, double t, double v = 1) { double w = .5 + .5 * sin(t * 6.283); if (pal == 1) return hsv(.0 + .14 * w, 1 - .25 * w, v * (.75 + .25 * w)); if (pal == 2) return hsv(.5 + .16 * w, .75 - .4 * w, v); if (pal == 3) return hsv(.36, .95 - .5 * w * w, v * (.45 + .55 * w)); return hsv(t, .8, v); }
int dim(int c, double k) { return int((c >> 16 & 255) * k) << 16 | int((c >> 8 & 255) * k) << 8 | int((c & 255) * k); }
void digit(int d, double x, double y, int sx, int sy, double t, int pal, double wob = 0) {
  auto g = d == 6 ? SIX : SEV;
  for (int pass = 0; pass < 2; pass++) for (int r = 0; r < GH * sy; r++) for (int c = 0; c < GW * sx; c++) if (g[r / sy][c / sx] == '#') {
    int px = (int)round(x) + c, py = (int)round(y + wob * sin(t * 5 + c * .12)) + r, k = col(pal, px * .008 + py * .025 - t * .35);
    if (pass) put(px, py, d == 6 ? '6' : '7', k, true); else put(px + 2, py + 1, ' ', dim(k, .28), true); }
}
struct Drop { double x, y, v; int d; }; vector<Drop> drops; double bx = 5, by = 3, vx = 26, vy = 11; int hits = 0; long total = 0; int lastBeat = -1;
void frame(int mode, int pal, double t, double dt) {
  scr.assign(Wd * Ht, Cell()); int s = max(1, min((Wd - 10) / (GW * 4 + 6), (Ht - 7) / (GH + 3))), sx = s * 2, sy = s; bool tiny = Ht < 22 || Wd < 58; if (tiny) sx = Wd >= 52 ? 2 : 1, sy = 1;
  int gw = GW * sx, gh = GH * sy, gap = 3 * sx; double cx = (Wd - gw * 2 - gap) / 2.0, cy = (Ht - 1 - gh) / 2.0; int beat = (int)floor(t * 1.9); if (beat != lastBeat) { lastBeat = beat; total++; }
  if (mode == 0) {                                                    // the hand move: one goes up while the other goes down
    double a = sin(t * 1.9 * 3.14159), am = max(1.0, min(5.0 * s, cy - 1)); a = (a < 0 ? -1 : 1) * pow(fabs(a), .6);
    for (int i = 0; i < Wd * Ht / 90; i++) { unsigned q = (i + 1) * 2654435761u; double px = (q >> 8) % Wd, py = fmod((q >> 20) % 997 + t * (2 + i % 4), Ht); put((int)px, (int)py, i % 2 ? '6' : '7', dim(col(pal, i * .07 + t * .2), .35)); }
    digit(6, cx, cy + a * am, sx, sy, t, pal); digit(7, cx + gw + gap, cy - a * am, sx, sy, t, pal);
  } else if (mode == 1) { digit(6, cx, cy, sx, sy, t, pal, 2.2 * s); digit(7, cx + gw + gap, cy, sx, sy, t + .6, pal, 2.2 * s); }
  else if (mode == 2) {
    size_t want = Wd * 2 / 3; while (drops.size() < want) drops.push_back({double(rand() % Wd), double(rand() % Ht) - Ht * (rand() % 100) / 100.0, 6 + rand() % 18 + 0.0, rand() % 2}); drops.resize(want);
    for (auto &d : drops) { d.y += d.v * dt; if (d.y - 9 > Ht) { d = {double(rand() % Wd), -1.0 - rand() % 8, 6 + rand() % 18 + 0.0, rand() % 2}; } for (int k = 0; k < 9; k++) put((int)d.x, (int)d.y - k, (int(d.y) - k + d.d) & 1 ? '6' : '7', dim(col(pal, d.x * .01 + t * .1), k ? .85 - k * .09 : 1)); }
    digit(6, cx, cy, sx, sy, t, pal); digit(7, cx + gw + gap, cy, sx, sy, t, pal);
  } else {
    int sx2 = Wd > 90 && Ht > 34 ? 2 : 1, w = GW * sx2 * 2 + 2 * sx2; int h = GH; double mx = max(1, Wd - w - 2), my = max(1, Ht - h - 2); bx += vx * dt; by += vy * dt; bool hit = false;
    if (bx < 0) { bx = 0; vx = fabs(vx); hit = true; } if (bx > mx) { bx = mx; vx = -fabs(vx); hit = true; } if (by < 0) { by = 0; vy = fabs(vy); hit = true; } if (by > my) { by = my; vy = -fabs(vy); hit = true; } if (hit) hits++;
    digit(6, bx, by, sx2, 1, t + hits * .37, pal); digit(7, bx + GW * sx2 + 2 * sx2, by, sx2, 1, t + hits * .37, pal);
  }
  int y = Ht - 1; for (int x = 0; x < Wd; x++) put(x, y, ' ', -1); string l = string(" ") + MODES[mode] + "  |  " + PALS[pal] + "  |  67s: " + to_string(mode == 3 ? hits : total), r = "SPACE mode   C colours   UP/DOWN speed   P pause   Q quit "; say(0, y, l, 0xFFFFFF); if ((int)(l.size() + r.size()) + 2 < Wd) say(Wd - (int)r.size(), y, r, 0x8A8F99);
}
string out() { string o = "\x1b[H"; int fg = -2, bg = -2; char b[40]; for (int y = 0; y < Ht; y++) { if (y) o += "\r\n"; for (int x = 0; x < Wd; x++) { auto &c = scr[y * Wd + x]; int nb = c.block ? c.c : -1; if (nb != bg) { bg = nb; if (bg < 0) o += "\x1b[49m"; else { snprintf(b, 40, "\x1b[48;2;%d;%d;%dm", bg >> 16, bg >> 8 & 255, bg & 255); o += b; } } int nf = c.block ? dim(c.c, .74) : c.c; if (c.ch != ' ' && nf != fg) { fg = nf; snprintf(b, 40, "\x1b[38;2;%d;%d;%dm", fg >> 16, fg >> 8 & 255, fg & 255); o += b; } o += c.ch; } } return o + "\x1b[0m"; }
#ifdef _WIN32
HANDLE H; void bye() { DWORD n; const char *e = "\x1b[0m\x1b[?25h\x1b[?1049l"; WriteFile(H, e, (DWORD)strlen(e), &n, 0); }
BOOL WINAPI ctrl(DWORD) { bye(); return FALSE; }
int main() {
  H = GetStdHandle(STD_OUTPUT_HANDLE); DWORD m = 0, n; if (!GetConsoleMode(H, &m) || !SetConsoleMode(H, m | ENABLE_PROCESSED_OUTPUT | 4 /*VT*/ | 8 /*no auto return*/)) { printf("67\n\n(This needs a real Windows 10/11 terminal window.)\n"); return 0; }
  SetConsoleCtrlHandler(ctrl, TRUE); SetConsoleTitleA("67"); srand(GetTickCount()); const char *i = "\x1b[?1049h\x1b[?25l\x1b[2J"; WriteFile(H, i, (DWORD)strlen(i), &n, 0); int mode = 0, pal = 0; double t = 0, sp = 1; bool pause = false; auto last = chrono::steady_clock::now();
  for (;;) {
    while (_kbhit()) { int k = _getch(); if (k == 0 || k == 224) { k = _getch(); if (k == 72) sp = min(4.0, sp * 1.25); if (k == 80) sp = max(.2, sp / 1.25); continue; } if (k == ' ') { mode = (mode + 1) % 4; } if (k == 'c' || k == 'C') pal = (pal + 1) % 4; if (k == 'p' || k == 'P') pause = !pause; if (k == 'q' || k == 'Q' || k == 27 || k == 3) { bye(); return 0; } }
    CONSOLE_SCREEN_BUFFER_INFO b; GetConsoleScreenBufferInfo(H, &b); int w = max(20, b.srWindow.Right - b.srWindow.Left + 1), h = max(8, b.srWindow.Bottom - b.srWindow.Top + 1); if (w != Wd || h != Ht) { Wd = w; Ht = h; const char *c = "\x1b[2J"; WriteFile(H, c, 4, &n, 0); }
    auto now = chrono::steady_clock::now(); double dt = pause ? 0 : min(.1, chrono::duration<double>(now - last).count()) * sp; last = now; t += dt; frame(mode, pal, t, dt); string o = out(); size_t p = 0; while (p < o.size()) { if (!WriteFile(H, o.data() + p, (DWORD)min<size_t>(o.size() - p, 32000), &n, 0) || !n) return 0; p += n; }
    this_thread::sleep_until(now + chrono::milliseconds(33));
  }
}
#else   // test harness: term W H mode palette time
int main(int c, char **v) { Wd = atoi(v[1]); Ht = atoi(v[2]); double t = 0, e = atof(v[5]); while (t < e) { t += .033; frame(atoi(v[3]), atoi(v[4]), t, .033); } fputs(out().c_str(), stdout); }
#endif
