// 67 Calculator - a perfectly normal calculator. Every answer is 67.
// Build: x86_64-w64-mingw32-g++ -std=c++17 -O2 -municode -mwindows calc.cpp calc_res.o -o Calculator.exe -static -lgdiplus -ldwmapi -lcomctl32 -lgdi32 -luser32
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
#include <commctrl.h>
#include <dwmapi.h>
#include <objidl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <cmath>
using namespace Gdiplus;
typedef std::wstring W;

enum Mode { STD, SCI, GRAPH, PROG, DATEC, CONV0 };            // converters follow CONV0
enum { SETTINGS = 90 };
enum Id { NONE = 0, BLOCK, NAV, NAVCLOSE, PIN, HIST, HCLOSE, TABH, TABM, TRASH,
  CE, CLR, BACK, PCT, INV, SQR, SQRT, NEG, DOT, EQ, ADD, SUB, MUL, DIV,
  MC, MR, MP, MM, MS, MV, SECOND, PI_, E_, ABS, EXP, MOD, LPAR, RPAR, FACT, POW, TENX, LOG, LN,
  DEG, FE, TRIG, FUNC, LSH, RSH, BITW, SHIFTM, WORDSZ, KEYPAD, BITS, RHEX, RDEC, ROCT, RBIN,
  DKIND, DFROM, DTO, DYM, DYP, DMM, DMP, DDM, DDP, DADD, CROW0, CROW1, CUNIT0, CUNIT1,
  GPLOT, GIN, GOUT, GHOME, GAREA, TSYS, TLIGHT, TDARK, SETB, DISPLAY,
  DIG = 100, NAVI = 300, HISTI = 400, MEMI = 700, BIT = 1000, GKEY = 1100 };

HWND hw; double dpi = 1; int mode = STD; bool dark = true; int theme = 0;
int hover = 0, press_ = 0, flash_ = 0; bool navOpen = false, panelOpen = false, pinned = false; int tab = 0;
int navScroll = 0, navMax = 0; float histScroll = 0;
wchar_t DEC_ = L'.', THO = L',';

// ---------- calculator state (nothing here ever does any maths) ----------
W entry = L"0", expr, term, lastOp, lastB; bool fresh = true, done = false, is67 = false, closed_ = false, pend = false; int paren = 0;
struct H { W e; }; std::vector<H> hist; int memN = 0;
bool second = false, fe = false; int degm = 0, radix = 10, wordsz = 0, shiftk = 0; bool bitpad = false;

W fmt(W s) {
  if (s.empty()) return L"0";
  bool neg = s[0] == L'-'; if (neg) s = s.substr(1);
  size_t p = s.find_first_of(L".e"); W a = s.substr(0, p), b = p == W::npos ? L"" : s.substr(p);
  if (mode == PROG && radix != 10) {
    int n = radix == 8 ? 3 : 4; W o; for (size_t i = 0; i < a.size(); i++) { if (i && (a.size() - i) % n == 0) o += L' '; o += a[i]; } return o;
  }
  W o; for (size_t i = 0; i < a.size(); i++) { if (i && (a.size() - i) % 3 == 0) o += THO; o += a[i]; }
  for (auto &c : b) if (c == L'.') c = DEC_;
  return (neg ? L"-" : L"") + o + b;
}
unsigned long long val() { return entry[0] == L'-' ? (unsigned long long)_wcstoi64(entry.c_str(), 0, radix) : _wcstoui64(entry.c_str(), 0, radix); }
W toBase(unsigned long long v, int r) { static const int bitsz[] = {64, 32, 16, 8}; int bz = bitsz[wordsz]; if (bz < 64) v &= (1ULL << bz) - 1; if (!v) return L"0";
  if (r == 10) { long long s = bz == 64 ? (long long)v : (v >> (bz - 1) & 1) ? (long long)v - (1LL << bz) : (long long)v; return std::to_wstring(s); }
  W o; while (v) { o = L"0123456789ABCDEF"[v % r] + o; v /= r; } return o; }
W grp(W a, int r) { int s = radix; int m = mode; radix = r; mode = PROG; W o = fmt(a); radix = s; mode = m; return o; }

void sixSeven() { entry = L"67"; is67 = true; fresh = true; }
W operand() { if (closed_) return L""; return term.empty() ? fmt(entry) : term; }
void clearAll() { entry = L"0"; expr = term = lastOp = lastB = L""; fresh = true; done = is67 = closed_ = pend = false; paren = 0; }
void log_(W e) { hist.insert(hist.begin(), H{e}); if (hist.size() > 200) hist.pop_back(); }
void startFresh() { if (done) { expr = L""; done = false; pend = false; } if (closed_) { closed_ = false; expr = L""; } term = L""; }
void digit(int d) {
  if (mode == PROG && d >= radix) return; if (mode != PROG && d > 9) return;
  if (fresh) { startFresh(); entry = L""; fresh = false; is67 = false; }
  if (entry == L"0") entry = L""; if (entry == L"-0") entry = L"-";
  size_t lim = mode == STD ? 16 : mode == PROG ? (radix == 2 ? 64u : radix == 8 ? 21u : radix == 10 ? 18u : 16u) : mode >= CONV0 ? 15 : 32, n = 0;
  for (wchar_t c : entry) if (iswalnum(c)) n++;
  if (n < lim) entry += L"0123456789ABCDEF"[d];
}
void dot() { if (mode == PROG) return; if (fresh) { startFresh(); entry = L"0"; fresh = false; is67 = false; } if (entry.find_first_of(L".e") == W::npos) entry += L'.'; }
void back() { if (fresh) { if (done) { expr = L""; done = false; pend = false; } return; } entry.pop_back(); if (entry.empty() || entry == L"-") entry = L"0"; }
void op(W s) {
  if (done) { expr = L""; done = false; pend = false; }
  if (pend && fresh && term.empty() && !closed_) { expr = expr.substr(0, expr.size() - lastOp.size() - 2) + L" " + s + L" "; lastOp = s; return; }
  W full = expr + operand();
  if (mode == STD && pend) { log_(full + L" ="); expr = L"67 " + s + L" "; sixSeven(); }
  else { bool first = !pend; expr = full + L" " + s + L" "; if (!first || closed_ || !term.empty()) sixSeven(); }
  term = L""; closed_ = false; pend = true; lastOp = s; fresh = true;
}
void equals() {
  if (done) { expr = lastOp.empty() ? L"67 =" : L"67 " + lastOp + L" " + lastB + L" ="; }
  else { W o = operand(); lastB = o.empty() ? L"67" : o; expr += o; while (paren > 0) { expr += L" )"; paren--; } expr += L" ="; }
  log_(expr); sixSeven(); done = true; pend = false; term = L""; closed_ = false; if (tab == 0) histScroll = 0;
}
void unary(W a, W b = L")") { W o = done ? W(L"67") : operand(); if (done) { expr = L""; done = false; pend = false; } if (closed_) { closed_ = false; expr = L""; o = L"67"; } term = a + o + b; sixSeven(); if (!pend) log_(term + L" ="); }
void constant(W n) { startFresh(); term = n; sixSeven(); }

// ---------- converters ----------
struct Conv { const wchar_t *name, *icon; std::vector<const wchar_t*> u; bool neg; };
std::vector<Conv> convs = {
 {L"Currency", L"$", {L"United States - Dollar", L"Europe - Euro", L"United Kingdom - Pound", L"Japan - Yen", L"Mexico - Peso", L"Spain - Euro", L"Argentina - Peso", L"Brazil - Real", L"Canada - Dollar", L"China - Yuan", L"Colombia - Peso", L"Chile - Peso", L"India - Rupee", L"Korea - Won", L"Peru - Sol", L"Switzerland - Franc"}, false},
 {L"Volume", L"ml", {L"Milliliters", L"Liters", L"Cubic meters", L"Teaspoons (US)", L"Tablespoons (US)", L"Fluid ounces (US)", L"Cups (US)", L"Pints (US)", L"Quarts (US)", L"Gallons (US)", L"Cubic inches", L"Cubic feet", L"Cubic yards"}, false},
 {L"Length", L"cm", {L"Centimeters", L"Inches", L"Nanometers", L"Microns", L"Millimeters", L"Meters", L"Kilometers", L"Feet", L"Yards", L"Miles", L"Nautical miles"}, false},
 {L"Weight and mass", L"kg", {L"Kilograms", L"Pounds", L"Carats", L"Milligrams", L"Centigrams", L"Decigrams", L"Dekagrams", L"Grams", L"Metric tonnes", L"Ounces", L"Stone", L"Short tons (US)", L"Long tons (UK)"}, false},
 {L"Temperature", L"\x00B0" L"C", {L"Celsius", L"Fahrenheit", L"Kelvin"}, true},
 {L"Energy", L"kJ", {L"Joules", L"Food calories", L"Electron volts", L"Kilojoules", L"Thermal calories", L"Foot-pounds", L"British thermal units"}, false},
 {L"Area", L"m\x00B2", {L"Square meters", L"Square feet", L"Square millimeters", L"Square centimeters", L"Hectares", L"Square kilometers", L"Square inches", L"Square yards", L"Acres", L"Square miles"}, false},
 {L"Speed", L"km/h", {L"Kilometers per hour", L"Miles per hour", L"Centimeters per second", L"Meters per second", L"Feet per second", L"Knots", L"Mach"}, false},
 {L"Time", L"min", {L"Hours", L"Minutes", L"Microseconds", L"Milliseconds", L"Seconds", L"Days", L"Weeks", L"Years"}, false},
 {L"Power", L"W", {L"Kilowatts", L"Horsepower (US)", L"Watts", L"Foot-pounds/minute", L"BTUs/minute"}, false},
 {L"Data", L"MB", {L"Megabytes", L"Gigabytes", L"Bits", L"Bytes", L"Kilobits", L"Kilobytes", L"Megabits", L"Gigabits", L"Terabytes", L"Petabytes", L"Exabytes"}, false},
 {L"Pressure", L"Pa", {L"Atmospheres", L"Bars", L"Kilopascals", L"Millimeters of mercury", L"Pascals", L"Pounds per square inch"}, false},
 {L"Angle", L"\x2220", {L"Degrees", L"Radians", L"Gradians"}, true}};
int cu[2] = {0, 1}, crow = 0;

// ---------- date ----------
SYSTEMTIME dA, dB; int dkind = 0; bool dadd = true; int dn[3] = {0, 0, 0}; HWND calPop = 0; int calWhich = 0;
W longDate(SYSTEMTIME s) { wchar_t b[128]; GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_LONGDATE, &s, 0, b, 128, 0); return b; }

// ---------- graph ----------
W geq, gshown; double gx = 0, gy = 0, gz = 1, ganim = 0; DWORD gstart = 0; bool gdrag = false; POINT gp; RectF gr;

// ---------- drawing ----------
struct Hit { RectF r; int id; }; std::vector<Hit> hits; Graphics *G;
Color cBg, cNum, cOp, cHov, cPr, cText, cDim, cAcc, cAccT, cPane, cLine, cHovOp;
void colors() {
  auto c = [](DWORD v) { return Color(255, v >> 16 & 255, v >> 8 & 255, v & 255); };
  if (dark) { cBg = c(0x202020); cNum = c(0x3B3B3B); cOp = c(0x323232); cHov = c(0x323232); cHovOp = c(0x3B3B3B); cPr = c(0x282828); cText = c(0xFFFFFF); cDim = c(0xA0A0A0); cAcc = c(0x4CC2FF); cAccT = c(0x000000); cPane = c(0x2B2B2B); cLine = c(0x3F3F3F); }
  else { cBg = c(0xF3F3F3); cNum = c(0xFFFFFF); cOp = c(0xF9F9F9); cHov = c(0xF6F6F6); cHovOp = c(0xEFEFEF); cPr = c(0xE9E9E9); cText = c(0x1B1B1B); cDim = c(0x606060); cAcc = c(0x005FB8); cAccT = c(0xFFFFFF); cPane = c(0xFAFAFA); cLine = c(0xDCDCDC); }
}
float S(double v) { return float(v * dpi); }
FontFamily *fam(bool semi) {
  static FontFamily *a = 0, *b = 0;
  if (!a) { a = new FontFamily(L"Segoe UI"); if (!a->IsAvailable()) a = FontFamily::GenericSansSerif()->Clone(); b = new FontFamily(L"Segoe UI Semibold"); if (!b->IsAvailable()) b = 0; }
  return semi && b ? b : a;
}
Font *font(double sz, bool semi) { static std::map<int, Font*> m; int px = int(S(sz) * 4), k = px * 2 + semi; auto &f = m[k]; if (!f) f = new Font(fam(semi), px / 4.f, semi && fam(true) == fam(false) ? FontStyleBold : FontStyleRegular, UnitPixel); return f; }
float tw(const W &s, double sz, bool semi) { RectF b; G->MeasureString(s.c_str(), -1, font(sz, semi), PointF(0, 0), StringFormat::GenericTypographic(), &b); return b.Width; }
void T(const W &s, RectF r, double sz, Color c, int al = 1, bool semi = false) {
  StringFormat f(StringFormat::GenericTypographic()); f.SetAlignment(al == 0 ? StringAlignmentNear : al == 1 ? StringAlignmentCenter : StringAlignmentFar);
  f.SetLineAlignment(StringAlignmentCenter); f.SetFormatFlags(StringFormatFlagsNoWrap | StringFormatFlagsNoClip); f.SetTrimming(StringTrimmingNone);
  SolidBrush b(c); G->DrawString(s.c_str(), -1, font(sz, semi), r, &f, &b);
}
void round_(RectF r, float d, Color c, bool border = false) {
  GraphicsPath p; d *= 2; p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90); p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90); p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90); p.CloseFigure();
  SolidBrush b(c); G->FillPath(&b, &p); if (border) { Pen pn(cLine, 1); G->DrawPath(&pn, &p); }
}
void ln(float w, Color c, std::vector<PointF> p) { Pen pn(c, S(w)); pn.SetLineJoin(LineJoinRound); pn.SetStartCap(LineCapRound); pn.SetEndCap(LineCapRound); G->DrawLines(&pn, p.data(), (int)p.size()); }
void icon(int id, float x, float y, Color c) {       // x,y = centre
  auto P = [&](double a, double b) { return PointF(x + S(a), y + S(b)); }; Pen pn(c, S(1.2));
  if (id == NAV) { ln(1.1f, c, {P(-7, -5), P(7, -5)}); ln(1.1f, c, {P(-7, 0), P(7, 0)}); ln(1.1f, c, {P(-7, 5), P(7, 5)}); }
  if (id == HIST) { G->DrawArc(&pn, x - S(7), y - S(7), S(14), S(14), 200, 320); ln(1.2f, c, {P(-7.5, -6.5), P(-6.6, -2.4), P(-2.6, -3)}); ln(1.2f, c, {P(0, -3.5), P(0, .8), P(3, .8)}); }
  if (id == PIN) { G->DrawRectangle(&pn, x - S(7), y - S(5), S(14), S(11)); ln(1.2f, c, {P(-3, 3), P(3, -2.5)}); ln(1.2f, c, {P(-.6, -2.7), P(3, -2.7), P(3, .8)}); }
  if (id == BACK) { ln(1.1f, c, {P(-9, 0), P(-4, -5.5), P(8, -5.5), P(8, 5.5), P(-4, 5.5), P(-9, 0)}); ln(1.1f, c, {P(-1, -2.3), P(3.6, 2.3)}); ln(1.1f, c, {P(3.6, -2.3), P(-1, 2.3)}); }
  if (id == TRASH) { ln(1.2f, c, {P(-6, -5), P(6, -5)}); ln(1.2f, c, {P(-2, -5), P(-2, -7), P(2, -7), P(2, -5)}); ln(1.2f, c, {P(-4.7, -5), P(-4, 7), P(4, 7), P(4.7, -5)}); }
  if (id == SETB) { G->DrawEllipse(&pn, x - S(2.4), y - S(2.4), S(4.8), S(4.8)); G->DrawEllipse(&pn, x - S(5.6), y - S(5.6), S(11.2), S(11.2)); for (int i = 0; i < 8; i++) { double a = i * 3.14159 / 4; ln(2.2f, c, {P(6 * cos(a), 6 * sin(a)), P(7 * cos(a), 7 * sin(a))}); } }
  if (id == KEYPAD) { SolidBrush b(c); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) G->FillEllipse(&b, x + S(-6 + j * 5), y + S(-6 + i * 5), S(2.4), S(2.4)); }
  if (id == BITS) { SolidBrush b(c); for (int i = 0; i < 2; i++) for (int j = 0; j < 4; j++) if ((i + j) % 2) G->FillEllipse(&b, x + S(-8 + j * 4.5), y + S(-4 + i * 5), S(3), S(3)); else G->DrawEllipse(&pn, x + S(-8 + j * 4.5), y + S(-4 + i * 5), S(3), S(3)); }
}
void chev(float x, float y, Color c) { ln(1.1f, c, {PointF(x - S(3.5), y - S(1.8)), PointF(x, y + S(1.8)), PointF(x + S(3.5), y - S(1.8))}); }
void rich(const W &s, RectF r, double sz, Color c, bool semi) {
  if (s.find_first_of(L"\1\2\3") == W::npos) return T(s, r, sz, c, 1, semi);
  for (int pass = 0; pass < 2; pass++) { static float tot; float x = r.X + (r.Width - tot) / 2; if (!pass) { tot = 0; x = 0; } int md = 0;
    for (wchar_t ch : s) { if (ch == 3) { if (pass) chev(x + S(5), r.Y + r.Height / 2 + S(1), c); x += S(9); continue; } if (ch < 5) { md = ch == 4 ? 0 : ch; continue; }
      double z = md ? sz * .68 : sz; float w = tw(W(1, ch), z, semi) + S(.4); if (pass) T(W(1, ch), RectF(x, r.Y + S(md == 1 ? -sz * .3 : md == 2 ? sz * .22 : 0), w, r.Height), z, c, 0, semi); x += w; }
    if (!pass) tot = x; }
}
enum Sty { SNUM, SOP, SACC, SFLAT };
void B(RectF r, int id, const W &lab, int st, double sz = 0, bool en = true, int ic = 0) {
  if (en) hits.push_back({r, id});
  bool h = en && hover == id && (!press_ || press_ == id), p = en && ((press_ == id && hover == id) || flash_ == id);
  Color bg = st == SNUM ? cNum : st == SOP ? cOp : cAcc, tx = st == SACC ? cAccT : cText;
  if (h) bg = st == SNUM ? cHov : st == SACC ? Color(255, BYTE(cAcc.GetR() * .92), BYTE(cAcc.GetG() * .92), BYTE(cAcc.GetB() * .92)) : cHovOp;
  if (p) { bg = st == SACC ? Color(255, BYTE(cAcc.GetR() * .82), BYTE(cAcc.GetG() * .82), BYTE(cAcc.GetB() * .82)) : cPr; }
  if (!en) tx = dark ? Color(255, 100, 100, 100) : Color(255, 165, 165, 165);
  if (st == SFLAT) { if (h || p) round_(r, S(4), p ? cPr : cHovOp); }
  else round_(r, S(4), bg, !dark);
  if (ic) icon(ic, r.X + r.Width / 2, r.Y + r.Height / 2, tx); else rich(lab, r, sz ? sz : st == SNUM ? 18 : 15, tx, st == SNUM);
}
struct K { int id; const wchar_t *l; int st; int ic; };
void grid(RectF r, int cols, const std::vector<K> &k, std::function<bool(int)> en = nullptr) {
  int rows = (int)(k.size() + cols - 1) / cols; float g = S(2), w = (r.Width - g * (cols - 1)) / cols, h = (r.Height - g * (rows - 1)) / rows;
  for (size_t i = 0; i < k.size(); i++) if (k[i].l) B(RectF(r.X + (i % cols) * (w + g), r.Y + (i / cols) * (h + g), w, h), k[i].id, k[i].l, k[i].st, 0, en ? en(k[i].id) : true, k[i].ic);
}
W title() { if (mode == SETTINGS) return L"Settings"; static const wchar_t *n[] = {L"Standard", L"Scientific", L"Graphing", L"Programmer", L"Date calculation"}; return mode < CONV0 ? n[mode] : convs[mode - CONV0].name; }
bool hasHist() { return mode == STD || mode == SCI || mode == PROG; }

void drawList(RectF r, bool tabs) {
  if (mode == PROG) tab = 1;
  float y = r.Y;
  if (tabs) { const wchar_t *n[] = {L"History", L"Memory"}; float x = r.X + S(12);
    for (int i = mode == PROG ? 1 : 0; i < 2; i++) { float w = tw(n[i], 14, true) + S(16); RectF q(x, y, w, S(34)); hits.push_back({q, TABH + i}); T(n[i], q, 14, hover == TABH + i ? cDim : cText, 1, true); if (tab == i) round_(RectF(x + w / 2 - S(10), y + S(31), S(20), S(3)), S(1.4), cAcc); x += w + S(4); } y += S(42); }
  RectF body(r.X, y, r.Width, r.GetBottom() - y - S(40)); G->SetClip(body);
  int n = tab ? memN : (int)hist.size(); float ih = tab ? S(60) : S(72), yy = y - histScroll;
  float mx = max(0.f, n * ih - body.Height); if (histScroll > mx) { histScroll = mx; yy = y - mx; }
  if (!n) T(tab ? L"There's nothing saved in memory." : L"There's no history yet.", RectF(r.X + S(16), y, r.Width, S(30)), 14, cText, 0);
  for (int i = 0; i < n; i++, yy += ih) { if (yy + ih < y || yy > body.GetBottom()) continue; RectF q(r.X + S(4), yy, r.Width - S(8), ih - S(2)), v = q; RectF::Intersect(v, q, body); int id = (tab ? MEMI : HISTI) + i; hits.push_back({v, id});
    if (hover == id) round_(q, S(4), cHovOp); q.Width -= S(12);
    if (tab) T(L"67", q, 24, cText, 2, true); else { W e = hist[i].e; while (e.size() > 4 && tw(e, 14, false) > q.Width - S(8)) e = e.substr(e[0] == L'\x2026' ? 2 : 1), e = L"\x2026" + e; T(e, RectF(q.X, q.Y + S(4), q.Width, S(24)), 14, cDim, 2); T(L"67", RectF(q.X, q.Y + S(28), q.Width, S(36)), 24, cText, 2, true); } }
  G->ResetClip();
  if (n) B(RectF(r.GetRight() - S(42), r.GetBottom() - S(38), S(34), S(32)), TRASH, L"", SFLAT, 0, true, TRASH);
}
void display(RectF r, const W &s, double mx, int al = 2, Color c = cText, bool semi = true) { double sz = mx; float w = tw(s, sz, semi); if (w > r.Width) sz = max(10.0, sz * r.Width / w * .98); T(s, r, sz, c, al, semi); }
void exprLine(RectF r) { W e = expr + (done || closed_ ? L"" : term); W s = e; while (s.size() > 3 && tw(s, 14, false) > r.Width) { e = e.substr(1); s = L"\x2039 " + e; } T(s, r, 14, cDim, 2); }
void drop(RectF r, int id, const W &s, double sz = 14, int al = 0) { hits.push_back({r, id}); if (hover == id) round_(r, S(4), press_ == id ? cPr : cHovOp); RectF q(r.X + S(8), r.Y, r.Width - S(28), r.Height); T(s, q, sz, cText, al); chev(min(r.GetRight() - S(12), al == 0 ? q.X + tw(s, sz, false) + S(12) : r.GetRight() - S(12)), r.Y + r.Height / 2 + S(1), cText); }

void drawGraph(RectF r) {
  gr = r; hits.push_back({r, GAREA}); G->SetClip(r); SolidBrush b(dark ? Color(255, 28, 28, 28) : Color(255, 255, 255, 255)); G->FillRectangle(&b, r);
  double u = min(r.Width, r.Height * 1.25f) / 11 * gz, cx = r.X + r.Width / 2 + gx * u, cy = r.Y + r.Height / 2 + gy * u;
  double step = 1; while (u * step < S(24)) step *= u * step * 2 < S(24) ? 5 : 2; while (u * step > S(90)) step /= 2;
  Pen gl(cLine, 1), ax(cDim, S(1.2));
  for (int i = (int)floor((r.X - cx) / u / step); i <= (r.GetRight() - cx) / u / step; i++) { float x = float(cx + i * step * u); G->DrawLine(i ? &gl : &ax, x, r.Y, x, r.GetBottom()); if (i) { wchar_t t[32]; swprintf(t, 32, L"%g", i * step); T(t, RectF(x - S(20), min(max((float)cy, r.Y), r.GetBottom() - S(16)) + S(1), S(40), S(14)), 10, cDim); } }
  for (int i = (int)floor((r.Y - cy) / u / step); i <= (r.GetBottom() - cy) / u / step; i++) { float y = float(cy + i * step * u); G->DrawLine(i ? &gl : &ax, r.X, y, r.GetRight(), y); if (i) { wchar_t t[32]; swprintf(t, 32, L"%g", -i * step); T(t, RectF(min(max((float)cx, r.X + S(26)), r.GetRight()) - S(44), y - S(7), S(40), S(14)), 10, cDim, 2); } }
  if (!gshown.empty()) {
    std::vector<std::vector<PointF>> st(2); auto P = [&](double x, double y) { return PointF(float(cx + x * u), float(cy - y * u)); };
    for (int i = 0; i <= 30; i++) { double t = i / 30.0, x = (1 - t) * (1 - t) * -1.1 + 2 * t * (1 - t) * -3.9 + t * t * -3.75, y = (1 - t) * (1 - t) * 3.1 + 2 * t * (1 - t) * 2.2 + t * t * -1.3; st[0].push_back(P(x, y)); }
    for (int i = 0; i <= 60; i++) { double a = 3.14159 + i / 60.0 * 6.28318; st[0].push_back(P(-2.25 + 1.5 * cos(a), -1.3 + 1.55 * sin(a))); }
    for (int i = 0; i <= 30; i++) st[1].push_back(P(.6 + 3.2 * i / 30, 3));
    for (int i = 0; i <= 45; i++) { double t = i / 45.0; st[1].push_back(P(3.8 - 2.1 * t - .35 * sin(t * 3.14159), 3 - 5.85 * t)); }
    int tot = int(st[0].size() + st[1].size()), left = int(tot * ganim); Pen pn(dark ? Color(255, 76, 194, 255) : Color(255, 0, 95, 184), S(3)); pn.SetLineJoin(LineJoinRound); pn.SetStartCap(LineCapRound); pn.SetEndCap(LineCapRound);
    for (auto &q : st) { int n = min(left, (int)q.size()); if (n > 1) G->DrawLines(&pn, q.data(), n); left -= n; }
  }
  G->ResetClip();
}

void render(Graphics &g, float w, float h) {
  G = &g; hits.clear(); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.Clear(cBg);
  bool wide = w > S(560) && hasHist(); float cw = wide ? w - S(w > S(900) ? 320 : 240) : w, m = S(4);
  // header
  B(RectF(m, m, S(40), S(36)), NAV, L"", SFLAT, 0, true, NAV);
  T(title(), RectF(S(52), m, S(260), S(36)), 20, cText, 0, true);
  if (mode == STD) { float x = S(52) + tw(title(), 20, true) + S(10); B(RectF(x, m, S(36), S(36)), PIN, L"", pinned ? SOP : SFLAT, 0, true, PIN); }
  if (hasHist() && !wide) { if (mode == PROG) B(RectF(cw - S(44), m, S(40), S(36)), HIST, L"M", SFLAT, 14); else B(RectF(cw - S(44), m, S(40), S(36)), HIST, L"", SFLAT, 0, true, HIST); }
  float top = S(44); RectF pad;
  RectF body(m, top, cw - 2 * m, h - top - m);
  auto memRow = [&](float y) { const wchar_t *n[] = {L"MC", L"MR", L"M+", L"M-", L"MS", L"M\3"}; float q = body.Width / 6; for (int i = 0; i < 6; i++) B(RectF(body.X + i * q, y, q - S(2), S(30)), MC + i, n[i], SFLAT, 12, i > 1 && i < 5 ? true : memN > 0); };
  if (mode == STD) {
    float dh = max(S(100), body.Height * .24f); exprLine(RectF(S(12), top, cw - S(24), S(22))); RectF d(S(12), top + S(20), cw - S(24), dh - S(24)); hits.push_back({d, DISPLAY}); display(d, fmt(entry), 46);
    memRow(top + dh); pad = RectF(body.X, top + dh + S(34), body.Width, h - m - (top + dh + S(34)));
    grid(pad, 4, {{PCT, L"%", SOP}, {CE, L"CE", SOP}, {CLR, L"C", SOP}, {BACK, L"", SOP, BACK}, {INV, L"\1" L"1\4/\2x", SOP}, {SQR, L"x\1" L"2", SOP}, {SQRT, L"\1" L"2\4\x221A" L"x", SOP}, {DIV, L"\x00F7", SOP},
      {DIG + 7, L"7", SNUM}, {DIG + 8, L"8", SNUM}, {DIG + 9, L"9", SNUM}, {MUL, L"\x00D7", SOP}, {DIG + 4, L"4", SNUM}, {DIG + 5, L"5", SNUM}, {DIG + 6, L"6", SNUM}, {SUB, L"\x2212", SOP},
      {DIG + 1, L"1", SNUM}, {DIG + 2, L"2", SNUM}, {DIG + 3, L"3", SNUM}, {ADD, L"+", SOP}, {NEG, L"+/\x2212", SNUM}, {DIG, L"0", SNUM}, {DOT, DEC_ == L',' ? L"," : L".", SNUM}, {EQ, L"=", SACC}});
  }
  if (mode == SCI) {
    float dh = max(S(92), body.Height * .2f); exprLine(RectF(S(12), top, cw - S(24), S(22))); RectF d(S(12), top + S(20), cw - S(24), dh - S(24)); hits.push_back({d, DISPLAY}); display(d, fe && is67 ? W(L"6") + DEC_ + L"7e+1" : fmt(entry), 46);
    float y = top + dh; const wchar_t *dn_[] = {L"DEG", L"RAD", L"GRAD"}; B(RectF(m, y, S(58), S(28)), DEG, dn_[degm], SFLAT, 12); B(RectF(m + S(60), y, S(58), S(28)), FE, L"F-E", fe ? SOP : SFLAT, 12); y += S(30); memRow(y); y += S(32);
    drop(RectF(m, y, S(130), S(28)), TRIG, L"Trigonometry", 13); drop(RectF(m + S(134), y, S(100), S(28)), FUNC, L"Function", 13); y += S(32);
    grid(RectF(body.X, y, body.Width, h - m - y), 5, {{SECOND, L"2\1nd", second ? SACC : SOP}, {PI_, L"\x03C0", SOP}, {E_, L"e", SOP}, {CLR, entry != L"0" && !fresh ? L"CE" : L"C", SOP}, {BACK, L"", SOP, BACK},
      {SQR, second ? L"x\1" L"3" : L"x\1" L"2", SOP}, {INV, L"\1" L"1\4/\2x", SOP}, {ABS, L"|x|", SOP}, {EXP, L"exp", SOP}, {MOD, L"mod", SOP},
      {SQRT, second ? L"\1" L"3\4\x221A" L"x" : L"\1" L"2\4\x221A" L"x", SOP}, {LPAR, L"(", SOP}, {RPAR, L")", SOP}, {FACT, L"n!", SOP}, {DIV, L"\x00F7", SOP},
      {POW, second ? L"\1y\4\x221A" L"x" : L"x\1y", SOP}, {DIG + 7, L"7", SNUM}, {DIG + 8, L"8", SNUM}, {DIG + 9, L"9", SNUM}, {MUL, L"\x00D7", SOP},
      {TENX, second ? L"2\1x" : L"10\1x", SOP}, {DIG + 4, L"4", SNUM}, {DIG + 5, L"5", SNUM}, {DIG + 6, L"6", SNUM}, {SUB, L"\x2212", SOP},
      {LOG, second ? L"log\2y\4x" : L"log", SOP}, {DIG + 1, L"1", SNUM}, {DIG + 2, L"2", SNUM}, {DIG + 3, L"3", SNUM}, {ADD, L"+", SOP},
      {LN, second ? L"e\1x" : L"ln", SOP}, {NEG, L"+/\x2212", SNUM}, {DIG, L"0", SNUM}, {DOT, DEC_ == L',' ? L"," : L".", SNUM}, {EQ, L"=", SACC}});
  }
  if (mode == PROG) {
    exprLine(RectF(S(12), top, cw - S(24), S(20))); RectF d(S(12), top + S(18), cw - S(24), S(50)); hits.push_back({d, DISPLAY}); display(d, fmt(entry), 38); float y = top + S(70);
    const wchar_t *rn[] = {L"HEX", L"DEC", L"OCT", L"BIN"}; int rr[] = {16, 10, 8, 2};
    for (int i = 0; i < 4; i++, y += S(27)) { RectF q(m, y, body.Width, S(26)); hits.push_back({q, RHEX + i}); if (hover == RHEX + i) round_(q, S(4), cHovOp); if (radix == rr[i]) round_(RectF(m, y + S(5), S(3), S(16)), S(1.4), cAcc); T(rn[i], RectF(m + S(12), y, S(40), S(26)), 12, cText, 0, radix == rr[i]); display(RectF(m + S(60), y, body.Width - S(68), S(26)), is67 ? L"67" : grp(toBase(val(), rr[i]), rr[i]), 13, 0, cText, false); }
    y += S(4); const wchar_t *ws[] = {L"QWORD", L"DWORD", L"WORD", L"BYTE"}; float q = body.Width / 5; B(RectF(m, y, q - S(2), S(30)), KEYPAD, L"", bitpad ? SFLAT : SOP, 0, true, KEYPAD); B(RectF(m + q, y, q - S(2), S(30)), BITS, L"", bitpad ? SOP : SFLAT, 0, true, BITS); B(RectF(m + 2 * q, y, q - S(2), S(30)), WORDSZ, ws[wordsz], SFLAT, 12); B(RectF(m + 3 * q, y, q - S(2), S(30)), MS, L"MS", SFLAT, 12); B(RectF(m + 4 * q, y, q - S(2), S(30)), MV, L"M\3", SFLAT, 12, memN > 0); y += S(33);
    if (bitpad) {
      unsigned long long v = val(); if (is67) v = 67; int n[] = {64, 32, 16, 8}; float bw = body.Width / 17.5f, rh = (h - m - y) / 4;
      for (int i = 63; i >= 0; i--) { int c = 15 - i % 16, ro = 3 - i / 16; RectF q2(m + c * bw + (c / 4) * bw * .5f, y + ro * rh, bw, S(30)); bool en = i < n[wordsz]; T(v >> i & 1 ? L"1" : L"0", q2, 15, !en ? cLine : v >> i & 1 ? cAcc : cText, 1, v >> i & 1); if (en) hits.push_back({q2, BIT + i}); if (i % 4 == 0) T(std::to_wstring(i), RectF(q2.X, q2.Y + S(26), bw, S(14)), 10, cDim); }
    } else {
      drop(RectF(m, y, S(90), S(28)), BITW, L"Bitwise", 13); drop(RectF(m + S(94), y, S(96), S(28)), SHIFTM, L"Bit shift", 13); y += S(31);
      grid(RectF(body.X, y, body.Width, h - m - y), 5, {{DIG + 10, L"A", SNUM}, {LSH, L"<<", SOP}, {RSH, L">>", SOP}, {CLR, entry != L"0" && !fresh ? L"CE" : L"C", SOP}, {BACK, L"", SOP, BACK}, {DIG + 11, L"B", SNUM}, {LPAR, L"(", SOP}, {RPAR, L")", SOP}, {MOD, L"%", SOP}, {DIV, L"\x00F7", SOP},
        {DIG + 12, L"C", SNUM}, {DIG + 7, L"7", SNUM}, {DIG + 8, L"8", SNUM}, {DIG + 9, L"9", SNUM}, {MUL, L"\x00D7", SOP}, {DIG + 13, L"D", SNUM}, {DIG + 4, L"4", SNUM}, {DIG + 5, L"5", SNUM}, {DIG + 6, L"6", SNUM}, {SUB, L"\x2212", SOP},
        {DIG + 14, L"E", SNUM}, {DIG + 1, L"1", SNUM}, {DIG + 2, L"2", SNUM}, {DIG + 3, L"3", SNUM}, {ADD, L"+", SOP}, {DIG + 15, L"F", SNUM}, {NEG, L"+/\x2212", SNUM}, {DIG, L"0", SNUM}, {DOT, L".", SNUM}, {EQ, L"=", SACC}},
        [](int id) { return id == DOT ? false : id >= DIG && id < DIG + 16 ? id - DIG < radix : true; });
    }
  }
  if (mode == DATEC) {
    float x = S(16), y = top + S(12); drop(RectF(x - S(8), y, S(270), S(34)), DKIND, dkind ? L"Add or subtract days" : L"Difference between dates", 15); y += S(56);
    auto dateBox = [&](const wchar_t *n, SYSTEMTIME s, int id) { T(n, RectF(x, y, S(100), S(20)), 14, cText, 0); y += S(24); RectF q(x, y, min(w - 2 * x, S(330)), S(36)); hits.push_back({q, id}); round_(q, S(4), hover == id ? cHovOp : cOp, true); T(longDate(s), RectF(q.X + S(12), q.Y, q.Width, q.Height), 14, cText, 0); chev(q.GetRight() - S(18), q.Y + q.Height / 2, cText); y += S(56); };
    dateBox(L"From", dA, DFROM);
    if (!dkind) { dateBox(L"To", dB, DTO); T(L"Difference", RectF(x, y, S(200), S(20)), 14, cText, 0); y += S(24); T(L"67 days", RectF(x, y, w, S(40)), 28, cText, 0, true); y += S(40); T(L"9 weeks, 4 days", RectF(x, y, w, S(24)), 14, cDim, 0); }
    else {
      B(RectF(x, y, S(100), S(32)), DADD, L"Add", dadd ? SACC : SOP, 14); B(RectF(x + S(106), y, S(100), S(32)), DADD, L"Subtract", dadd ? SOP : SACC, 14); y += S(48);
      const wchar_t *n[] = {L"Years", L"Months", L"Days"}; for (int i = 0; i < 3; i++) { float q = x + i * S(102); T(n[i], RectF(q, y, S(90), S(20)), 14, cText, 0); B(RectF(q, y + S(24), S(26), S(32)), DYM + i * 2, L"\x2212", SOP, 15); T(std::to_wstring(dn[i]), RectF(q + S(26), y + S(24), S(40), S(32)), 15, cText); B(RectF(q + S(66), y + S(24), S(26), S(32)), DYP + i * 2, L"+", SOP, 15); } y += S(80);
      SYSTEMTIME r = dA; r.wMonth = 6; r.wDay = 7; FILETIME f; SystemTimeToFileTime(&r, &f); FileTimeToSystemTime(&f, &r); T(L"Date", RectF(x, y, S(200), S(20)), 14, cText, 0); y += S(24); T(L"6/7", RectF(x, y, w, S(40)), 28, cText, 0, true); y += S(40); T(longDate(r), RectF(x, y, w, S(24)), 14, cDim, 0);
    }
  }
  if (mode >= CONV0 && mode != SETTINGS) {
    Conv &c = convs[mode - CONV0]; float ph = min(max(S(230), body.Height * .5f), S(420)), y = top + S(4), dh = max(S(84), (body.Height - ph - S(56)) / 2);
    for (int i = 0; i < 2; i++) { RectF q(S(12), y, w - S(24), dh - S(36)); hits.push_back({q, CROW0 + i}); W s = i == crow ? fmt(entry) : L"67"; if (mode == CONV0) { s = (std::vector<W>{L"$", L"\x20AC", L"\x00A3", L"\x00A5", L"$", L"\x20AC", L"$", L"R$", L"$", L"\x00A5", L"$", L"$", L"\x20B9", L"\x20A9", L"S/", L"Fr."})[cu[i]] + L" " + s; } display(q, s, 42, 0, cText, i == crow); drop(RectF(S(4), y + dh - S(36), min(w - S(8), S(320)), S(30)), CUNIT0 + i, c.u[cu[i]], 14); y += dh; }
    if (mode == CONV0) T(L"1 of anything = 67 of anything else", RectF(S(12), y, w, S(20)), 12, cDim, 0); else { T(L"About equal to", RectF(S(12), y, w, S(18)), 12, cDim, 0); W s = W(L"67 ") + c.u[(cu[1] + 1) % c.u.size()] + L"   67 bananas"; T(s, RectF(S(12), y + S(18), w, S(22)), 14, cText, 0); }
    grid(RectF(body.X, h - m - ph, body.Width, ph), 3, {{0, 0, 0}, {CE, L"CE", SOP}, {BACK, L"", SOP, BACK}, {DIG + 7, L"7", SNUM}, {DIG + 8, L"8", SNUM}, {DIG + 9, L"9", SNUM}, {DIG + 4, L"4", SNUM}, {DIG + 5, L"5", SNUM}, {DIG + 6, L"6", SNUM}, {DIG + 1, L"1", SNUM}, {DIG + 2, L"2", SNUM}, {DIG + 3, L"3", SNUM}, {NEG, c.neg ? L"+/\x2212" : 0, SNUM}, {DIG, L"0", SNUM}, {DOT, DEC_ == L',' ? L"," : L".", SNUM}});
  }
  if (mode == GRAPH) {
    bool wd = w > S(620); RectF ga = wd ? RectF(m, top, w - S(330), h - top - m) : RectF(m, top, w - 2 * m, (h - top) * .42f); drawGraph(ga);
    const wchar_t *z[] = {L"+", L"\x2212", L"\x2302"}; for (int i = 0; i < 3; i++) B(RectF(ga.GetRight() - S(36), ga.GetBottom() - S(104) + i * S(33), S(30), S(30)), GIN + i, i == 2 ? L"1:1" : z[i], SOP, i == 2 ? 11 : 15);
    RectF p = wd ? RectF(w - S(324), top, S(320), h - top - m) : RectF(m, ga.GetBottom() + S(6), w - 2 * m, h - ga.GetBottom() - S(6) - m);
    RectF q(p.X, p.Y, p.Width, S(42)); round_(q, S(4), cOp, true); round_(RectF(q.X + S(6), q.Y + S(7), S(32), S(28)), S(4), cAcc); T(L"y =", RectF(q.X + S(6), q.Y + S(7), S(32), S(28)), 13, cAccT);
    if (geq.empty()) T(L"Enter an expression", RectF(q.X + S(48), q.Y, q.Width - S(56), q.Height), 15, cDim, 0); else display(RectF(q.X + S(48), q.Y, q.Width - S(56), q.Height), geq + L"|", 16, 0, cText, false);
    float y = q.GetBottom(); T(gshown.empty() ? L"" : L"Zeros: 67    Minimum: 67    Maximum: 67    Slope: 67", RectF(p.X, y, p.Width, S(24)), 11.5, cDim); y += S(26);
    grid(RectF(p.X, y, p.Width, p.GetBottom() - y), 5, {{GKEY, L"sin", SOP}, {GKEY + 1, L"cos", SOP}, {GKEY + 2, L"tan", SOP}, {CLR, L"C", SOP}, {BACK, L"", SOP, BACK}, {GKEY + 3, L"x", SOP}, {GKEY + 4, L"^", SOP}, {GKEY + 5, L"\x221A", SOP}, {GKEY + 6, L"|", SOP}, {DIV, L"\x00F7", SOP},
      {GKEY + 7, L"(", SOP}, {DIG + 7, L"7", SNUM}, {DIG + 8, L"8", SNUM}, {DIG + 9, L"9", SNUM}, {MUL, L"\x00D7", SOP}, {GKEY + 8, L")", SOP}, {DIG + 4, L"4", SNUM}, {DIG + 5, L"5", SNUM}, {DIG + 6, L"6", SNUM}, {SUB, L"\x2212", SOP},
      {GKEY + 9, L"\x03C0", SOP}, {DIG + 1, L"1", SNUM}, {DIG + 2, L"2", SNUM}, {DIG + 3, L"3", SNUM}, {ADD, L"+", SOP}, {GKEY + 10, L"e", SOP}, {GKEY + 11, L"ln", SOP}, {DIG, L"0", SNUM}, {DOT, L".", SNUM}, {EQ, L"Plot", SACC}});
  }
  if (mode == SETTINGS) { float y = top + S(16); T(L"App theme", RectF(S(16), y, w, S(24)), 16, cText, 0, true); y += S(34); const wchar_t *n[] = {L"Use system setting", L"Light", L"Dark"};
    for (int i = 0; i < 3; i++, y += S(38)) { RectF q(S(12), y, min(w - S(24), S(320)), S(34)); hits.push_back({q, TSYS + i}); if (hover == TSYS + i) round_(q, S(4), cHovOp); Pen p(theme == i ? cAcc : cDim, S(theme == i ? 5 : 1.2)); float rr = S(theme == i ? 6 : 8); G->DrawEllipse(&p, S(30) - rr, y + S(17) - rr, rr * 2, rr * 2); T(n[i], RectF(S(50), y, w, S(34)), 14, cText, 0); }
    y += S(20); T(L"About", RectF(S(16), y, w, S(24)), 16, cText, 0, true); y += S(30); T(L"67 Calculator, version 6.7", RectF(S(16), y, w, S(22)), 14, cText, 0); T(L"Accuracy: 67%", RectF(S(16), y + S(24), w, S(22)), 14, cDim, 0); }
  if (wide) { drawList(RectF(cw + S(2), m, w - cw - S(6), h - 2 * m), true); }
  else if (panelOpen && hasHist()) { hits.push_back({RectF(0, 0, w, h), HCLOSE}); SolidBrush sh(Color(90, 0, 0, 0)); G->FillRectangle(&sh, 0.f, 0.f, w, h); RectF p(0, h * .36f, w, h * .64f + S(10)); round_(p, S(8), cPane, true); hits.push_back({p, BLOCK}); drawList(RectF(0, p.Y + S(8), w, h - p.Y - S(10)), true); }
  if (navOpen) {
    float pw = min(w - S(40), S(256)); hits.push_back({RectF(0, 0, w, h), NAVCLOSE}); round_(RectF(-S(10), 0, pw + S(10), h), S(8), cPane, true); hits.push_back({RectF(0, 0, pw, h), BLOCK}); B(RectF(m, m, S(40), S(36)), NAVCLOSE, L"", SFLAT, 0, true, NAV);
    RectF vb(0, S(46), pw, h - S(46) - S(48)); G->SetClip(vb); float y = vb.Y - S(navScroll);
    static const wchar_t *mi[] = {L"\x00B1", L"\x0192x", L"y=", L"</>", L"31"}; int keep = mode;
    auto item = [&](int k, W n, W ic) { RectF q(m, y, pw - 2 * m, S(38)), v; RectF::Intersect(v, q, vb); int id = NAVI + k; if (v.Height > 0) hits.push_back({v, id}); if (keep == k || hover == id) round_(q, S(4), cHovOp); if (keep == k) round_(RectF(m, y + S(11), S(3), S(16)), S(1.4), cAcc); T(ic, RectF(m + S(4), y, S(36), S(38)), ic.size() > 2 ? 11 : 14, cText); T(n, RectF(m + S(48), y, pw, S(38)), 14, cText, 0); y += S(40); };
    auto head = [&](W n) { T(n, RectF(m + S(12), y, pw, S(38)), 14, cText, 0, true); y += S(38); };
    head(L"Calculator"); for (int i = 0; i < CONV0; i++) { mode = i; item(i, title(), mi[i]); } mode = keep; head(L"Converter"); for (size_t i = 0; i < convs.size(); i++) item(CONV0 + (int)i, convs[i].name, convs[i].icon);
    navMax = max(0, int((y + S(navScroll) - vb.Y - vb.Height) / dpi)); G->ResetClip(); Pen pl(cLine, 1); G->DrawLine(&pl, 0.f, h - S(46), pw, h - S(46));
    RectF q(m, h - S(42), pw - 2 * m, S(38)); hits.push_back({q, SETB}); if (hover == SETB || mode == SETTINGS) round_(q, S(4), cHovOp); icon(SETB, m + S(22), q.Y + S(19), cText); T(L"Settings", RectF(m + S(48), q.Y, pw, S(38)), 14, cText, 0);
  }
}

// ---------- actions ----------
void redraw() { InvalidateRect(hw, 0, FALSE); }
void applyTheme() {
  DWORD v = 1, n = 4; if (theme == 0) RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, 0, &v, &n); dark = theme == 2 || (theme == 0 && !v); colors();
  BOOL d = dark; DwmSetWindowAttribute(hw, 20, &d, 4); COLORREF c = RGB(cBg.GetR(), cBg.GetG(), cBg.GetB()); DwmSetWindowAttribute(hw, 35, &c, 4);
  if (HMODULE u = LoadLibraryW(L"uxtheme.dll")) { typedef int(WINAPI * A)(int); typedef void(WINAPI * F)(); A a = (A)(void *)GetProcAddress(u, MAKEINTRESOURCEA(135)); F f = (F)(void *)GetProcAddress(u, MAKEINTRESOURCEA(136)); if (a) a(dark ? 2 : 3); if (f) f(); }
  redraw();
}
int menu(const std::vector<W> &v, int id, int chk = -1) { HMENU m = CreatePopupMenu(); for (size_t i = 0; i < v.size(); i++) AppendMenuW(m, v[i] == L"-" ? MF_SEPARATOR : MF_STRING | ((int)i == chk ? MF_CHECKED : 0), i + 1, v[i].c_str()); POINT p; GetCursorPos(&p); for (auto &h : hits) if (h.id == id && id != DISPLAY) { p = {(LONG)h.r.X, (LONG)h.r.GetBottom()}; ClientToScreen(hw, &p); } int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, hw, 0); DestroyMenu(m); return r - 1; }
void setMode(int m) { mode = m; navOpen = panelOpen = false; crow = 0; cu[0] = 0; cu[1] = 1; clearAll(); if (m == PROG) tab = 1; else if (m < CONV0) tab = 0; radix = 10; SetWindowTextW(hw, L"Calculator"); }
void plot() { if (geq.empty()) return; gshown = geq; ganim = 0; gstart = GetTickCount(); SetTimer(hw, 2, 15, 0); }
void copy_() { W s = mode == GRAPH ? geq : fmt(entry); if (OpenClipboard(hw)) { EmptyClipboard(); HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * 2); memcpy(GlobalLock(g), s.c_str(), (s.size() + 1) * 2); GlobalUnlock(g); SetClipboardData(CF_UNICODETEXT, g); CloseClipboard(); } }
void charIn(wchar_t c);
void paste_() { W s; if (OpenClipboard(hw)) { if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) { if (auto p = (wchar_t *)GlobalLock(h)) { s = p; GlobalUnlock(h); } } CloseClipboard(); } if (s.size() > 200) s.resize(200); for (wchar_t c : s) if (c >= 32 && c != THO) charIn(c); }
LRESULT CALLBACK CalProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_NOTIFY && ((NMHDR *)l)->code == MCN_SELECT) { SYSTEMTIME s = ((NMSELCHANGE *)l)->stSelStart; FILETIME f; s.wHour = 12; s.wMinute = s.wSecond = s.wMilliseconds = 0; SystemTimeToFileTime(&s, &f); FileTimeToSystemTime(&f, &s); (calWhich ? dB : dA) = s; PostMessage(h, WM_CLOSE, 0, 0); redraw(); }
  if (m == WM_ACTIVATE && LOWORD(w) == WA_INACTIVE) PostMessage(h, WM_CLOSE, 0, 0);
  if (m == WM_DESTROY) calPop = 0; return DefWindowProcW(h, m, w, l);
}
void calendar(int which, int id) {
  if (calPop) return; calWhich = which; RECT rc; POINT p = {0, 0}; for (auto &h : hits) if (h.id == id) p = {(LONG)h.r.X, (LONG)h.r.GetBottom()}; ClientToScreen(hw, &p);
  calPop = CreateWindowExW(WS_EX_TOOLWINDOW, L"CalPop67", L"", WS_POPUP | WS_BORDER, p.x, p.y, 10, 10, hw, 0, 0, 0); HWND c = CreateWindowExW(0, MONTHCAL_CLASSW, L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, calPop, 0, 0, 0);
  HFONT f = CreateFontW(-(int)S(14), 0, 0, 0, 400, 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI"); SendMessage(c, WM_SETFONT, (WPARAM)f, 0); auto q = [](Color x) { return RGB(x.GetR(), x.GetG(), x.GetB()); };
  SendMessage(c, MCM_SETCOLOR, MCSC_BACKGROUND, q(cPane)); SendMessage(c, MCM_SETCOLOR, MCSC_MONTHBK, q(cPane)); SendMessage(c, MCM_SETCOLOR, MCSC_TEXT, q(cText)); SendMessage(c, MCM_SETCOLOR, MCSC_TITLEBK, q(cAcc)); SendMessage(c, MCM_SETCOLOR, MCSC_TITLETEXT, q(cAccT)); SendMessage(c, MCM_SETCOLOR, MCSC_TRAILINGTEXT, q(cDim));
  SendMessage(c, MCM_SETCURSEL, 0, (LPARAM)&(which ? dB : dA)); SendMessage(c, MCM_GETMINREQRECT, 0, (LPARAM)&rc); MoveWindow(c, 0, 0, rc.right, rc.bottom, 1); SetWindowPos(calPop, HWND_TOP, p.x, p.y + 4, rc.right + 2, rc.bottom + 2, SWP_SHOWWINDOW); SetFocus(c);
}
void act(int id) {
  if (mode == GRAPH && !navOpen) {
    static const wchar_t *gk[] = {L"sin(", L"cos(", L"tan(", L"x", L"^", L"\x221A(", L"|", L"(", L")", L"\x03C0", L"e", L"ln("}; W a;
    if (id >= DIG && id < DIG + 10) a = wchar_t(L'0' + id - DIG); if (id >= GKEY && id < GKEY + 12) a = gk[id - GKEY];
    if (id == ADD) a = L"+"; if (id == SUB) a = L"\x2212"; if (id == MUL) a = L"\x00D7"; if (id == DIV) a = L"\x00F7"; if (id == DOT) a = L".";
    if (!a.empty()) { if (geq.size() < 80) geq += a; return redraw(); }
    if (id == BACK) { if (!geq.empty()) geq.pop_back(); return redraw(); } if (id == CLR || id == CE) { geq = gshown = L""; return redraw(); } if (id == EQ) { plot(); return redraw(); }
  }
  if (id >= DIG && id < DIG + 16) digit(id - DIG);
  else if (id >= NAVI && id < HISTI) setMode(id - NAVI);
  else if (id >= HISTI && id < MEMI) { expr = hist[id - HISTI].e; term = L""; sixSeven(); done = true; pend = closed_ = false; paren = 0; lastOp = L""; panelOpen = false; }
  else if (id >= MEMI && id < BIT) { startFresh(); sixSeven(); panelOpen = false; }
  else if (id >= BIT && id < BIT + 64) { startFresh(); sixSeven(); }
  else switch (id) {
    case NAV: navOpen = true; navScroll = 0; break; case NAVCLOSE: navOpen = false; break; case SETB: setMode(SETTINGS); break;
    case PIN: pinned = !pinned; SetWindowPos(hw, pinned ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); break;
    case HIST: panelOpen = !panelOpen; histScroll = 0; break; case HCLOSE: panelOpen = false; break; case TABH: case TABM: tab = id - TABH; histScroll = 0; break; case TRASH: if (tab) memN = 0; else hist.clear(); break;
    case CE: entry = L"0"; term = L""; is67 = false; fresh = true; if (done) { expr = L""; done = false; pend = false; } break;
    case CLR: if (mode != STD && entry != L"0" && !fresh) { entry = L"0"; } else clearAll(); break;
    case BACK: back(); break; case DOT: dot(); break; case EQ: if (mode < DATEC) equals(); break;
    case ADD: op(L"+"); break; case SUB: op(L"-"); break; case MUL: op(L"\x00D7"); break; case DIV: op(L"\x00F7"); break; case MOD: op(mode == PROG ? L"%" : L"Mod"); break; case LSH: op(L"Lsh"); break; case RSH: op(L"Rsh"); break;
    case POW: op(second ? L"yroot" : L"^"); break; case PCT: startFresh(); sixSeven(); if (pend) term = L"67"; break;
    case NEG: if (fresh && (is67 || done)) unary(L"negate("); else if (entry != L"0") entry = entry[0] == L'-' ? entry.substr(1) : L"-" + entry; break;
    case INV: unary(L"1/("); break; case SQR: unary(second && mode == SCI ? L"cube(" : L"sqr("); break; case SQRT: unary(second && mode == SCI ? L"cuberoot(" : L"\x221A("); break; case ABS: unary(L"abs("); break; case FACT: unary(L"fact("); break; case TENX: unary(second ? L"2^(" : L"10^("); break; case LOG: if (second) op(L"log base"); else unary(L"log("); break; case LN: unary(second ? L"e^(" : L"ln("); break;
    case EXP: if (!fresh && entry.find(L'e') == W::npos) entry += L"e+0"; break; case PI_: constant(L"\x03C0"); break; case E_: constant(L"e"); break;
    case LPAR: if (done) { expr = L""; done = pend = false; } if (closed_) break; expr += L"( "; paren++; entry = L"0"; fresh = true; is67 = false; break;
    case RPAR: if (paren > 0) { expr += operand() + L" )"; paren--; term = L""; sixSeven(); closed_ = true; } break;
    case SECOND: second = !second; break; case DEG: degm = (degm + 1) % 3; break; case FE: fe = !fe; break;
    case MC: memN = 0; break; case MR: startFresh(); sixSeven(); break; case MP: case MM: if (!memN) memN = 1; fresh = true; break; case MS: if (memN < 99) memN++; fresh = true; break; case MV: tab = 1; panelOpen = !panelOpen; histScroll = 0; break;
    case WORDSZ: wordsz = (wordsz + 1) % 4; if (!is67) entry = toBase(val(), radix); break; case KEYPAD: bitpad = false; break; case BITS: bitpad = true; break;
    case RHEX: case RDEC: case ROCT: case RBIN: { int rr[] = {16, 10, 8, 2}; auto v = val(); radix = rr[id - RHEX]; if (!is67) entry = toBase(v, radix); break; }
    case TRIG: { static const std::vector<W> n = {L"sin", L"cos", L"tan", L"sec", L"csc", L"cot", L"-", L"sin\x207B\x00B9", L"cos\x207B\x00B9", L"tan\x207B\x00B9", L"-", L"sinh", L"cosh", L"tanh"}; int r = menu(n, id); if (r >= 0) unary(n[r] + L"("); break; }
    case FUNC: { static const std::vector<W> n = {L"|x|  abs", L"\x230Ax\x230B  floor", L"\x2308x\x2309  ceil", L"rand", L"dms", L"degrees"}, f = {L"abs", L"floor", L"ceil", L"rand", L"dms", L"degrees"}; int r = menu(n, id); if (r >= 0) unary(f[r] + L"("); break; }
    case BITW: { static const std::vector<W> n = {L"AND", L"OR", L"NOT", L"NAND", L"NOR", L"XOR"}; int r = menu(n, id); if (r == 2) unary(L"NOT("); else if (r >= 0) op(n[r]); break; }
    case SHIFTM: { int r = menu({L"Arithmetic shift", L"Logical shift", L"Rotate circular shift", L"Rotate through carry"}, id, shiftk); if (r >= 0) shiftk = r; break; }
    case DKIND: { int r = menu({L"Difference between dates", L"Add or subtract days"}, id, dkind); if (r >= 0) dkind = r; break; }
    case DFROM: calendar(0, id); break; case DTO: calendar(1, id); break; case DADD: dadd = !dadd; break;
    case DYM: case DYP: case DMM: case DMP: case DDM: case DDP: { int &v = dn[(id - DYM) / 2]; v = max(0, min(999, v + ((id - DYM) % 2 ? 1 : -1))); break; }
    case CROW0: case CROW1: if (crow != id - CROW0) { crow = id - CROW0; sixSeven(); } break;
    case CUNIT0: case CUNIT1: { auto &u = convs[mode - CONV0].u; int r = menu(std::vector<W>(u.begin(), u.end()), id, cu[id - CUNIT0]); if (r >= 0) cu[id - CUNIT0] = r; break; }
    case GIN: gz = min(8.0, gz * 1.3); break; case GOUT: gz = max(.1, gz / 1.3); break; case GHOME: gz = 1; gx = gy = 0; break;
    case TSYS: case TLIGHT: case TDARK: theme = id - TSYS; applyTheme(); break;
  }
  redraw();
}
void keyAct(int id) { flash_ = id; SetTimer(hw, 1, 100, 0); act(id); }
void charIn(wchar_t c) {
  if (mode == DATEC || mode == SETTINGS) return;
  if (mode == GRAPH) { if (c == L'\r') act(EQ); else if (c == 8) act(BACK); else if (c == 27) act(CLR); else if (c >= 32 && geq.size() < 80) { geq += c; redraw(); } return; }
  bool cv = mode >= CONV0, sc = mode == SCI;
  if (c >= L'0' && c <= L'9') return keyAct(DIG + c - L'0'); if (mode == PROG && radix == 16 && towupper(c) >= L'A' && towupper(c) <= L'F') return keyAct(DIG + 10 + towupper(c) - L'A');
  if (c == L'.' || c == L',') return keyAct(DOT); if (c == 8) return keyAct(BACK); if (c == 27) return keyAct(cv ? CE : CLR); if (cv) return;
  switch (c) { case L'\r': case L'=': return keyAct(EQ); case L'+': return keyAct(ADD); case L'-': case 0x2212: return keyAct(SUB); case L'*': case 0xD7: return keyAct(MUL); case L'/': case 0xF7: return keyAct(DIV); case L'%': return keyAct(mode == STD ? PCT : MOD);
    case L'@': if (mode != PROG) keyAct(SQRT); return; case L'r': case L'R': if (mode != PROG) keyAct(INV); return; case L'q': case L'Q': if (mode != PROG) keyAct(SQR); return; case L'(': if (mode != STD) keyAct(LPAR); return; case L')': if (mode != STD) keyAct(RPAR); return;
    case L'!': if (sc) keyAct(FACT); return; case L'^': case L'y': if (sc) keyAct(POW); return; case L'p': if (sc) keyAct(PI_); return; case L'e': if (sc) keyAct(E_); return; case L'l': if (sc) keyAct(LOG); return; case L'n': if (sc) keyAct(LN); return; case L'<': if (mode == PROG) keyAct(LSH); return; case L'>': if (mode == PROG) keyAct(RSH); return; }
}
int hit(int x, int y) { for (size_t i = hits.size(); i--;) if (hits[i].r.Contains((REAL)x, (REAL)y)) return hits[i].id; return 0; }
LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r); int cw = max(1L, r.right), ch = max(1L, r.bottom); HDC md = CreateCompatibleDC(dc); HBITMAP bm = CreateCompatibleBitmap(dc, cw, ch), ob = (HBITMAP)SelectObject(md, bm); { Graphics g(md); render(g, (float)cw, (float)ch); } BitBlt(dc, 0, 0, cw, ch, md, 0, 0, SRCCOPY); SelectObject(md, ob); DeleteObject(bm); DeleteDC(md); EndPaint(h, &ps); return 0; }
    case WM_SIZE: redraw(); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO *)l)->ptMinTrackSize = {(LONG)S(336), (LONG)S(520)}; return 0;
    case WM_DPICHANGED: { dpi = LOWORD(w) / 96.0; RECT *r = (RECT *)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER); redraw(); return 0; }
    case WM_SETTINGCHANGE: if (theme == 0) applyTheme(); return 0;
    case WM_MOUSEMOVE: { int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l); if (gdrag) { double u = min(gr.Width, gr.Height * 1.25f) / 11 * gz; gx += (x - gp.x) / u; gy += (y - gp.y) / u; gp = {x, y}; redraw(); return 0; } int i = hit(x, y); if (i != hover) { hover = i; redraw(); } TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); return 0; }
    case WM_MOUSELEAVE: hover = 0; redraw(); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: { int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l); hover = press_ = hit(x, y); SetCapture(h); if (press_ == GAREA) { gdrag = true; gp = {x, y}; } redraw(); return 0; }
    case WM_LBUTTONUP: { int i = hit(GET_X_LPARAM(l), GET_Y_LPARAM(l)), p = press_; press_ = 0; gdrag = false; ReleaseCapture(); redraw(); if (i && i == p) act(i); return 0; }
    case WM_RBUTTONUP: if (hit(GET_X_LPARAM(l), GET_Y_LPARAM(l)) == DISPLAY) { int r = menu({L"Copy\tCtrl+C", L"Paste\tCtrl+V"}, DISPLAY); if (r == 0) copy_(); if (r == 1) paste_(); } return 0;
    case WM_MOUSEWHEEL: { int d = GET_WHEEL_DELTA_WPARAM(w); if (navOpen) navScroll = max(0, min(navMax, navScroll - d / 2)); else if (mode == GRAPH) gz = max(.1, min(8.0, gz * (d > 0 ? 1.12 : 1 / 1.12))); else histScroll = max(0.f, histScroll - S(d / 2)); redraw(); return 0; }
    case WM_TIMER: if (w == 1) { KillTimer(h, 1); flash_ = 0; } if (w == 2) { ganim = min(1.0, (GetTickCount() - gstart) / 1200.0); if (ganim >= 1) KillTimer(h, 2); } redraw(); return 0;
    case WM_CHAR: if (navOpen || panelOpen) { if (w == 27) { navOpen = panelOpen = false; redraw(); } return 0; } if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) return 0; charIn((wchar_t)w); return 0;
    case WM_KEYDOWN: { bool ctl = GetKeyState(VK_CONTROL) < 0; if (w == VK_DELETE) keyAct(CE); if (w == VK_F9) keyAct(NEG); if (ctl && w == 'C') copy_(); if (ctl && w == 'V') paste_();
      if (ctl && hasHist()) { if (w == 'H') act(HIST); if (w == 'M') act(MS); if (w == 'R') act(MR); if (w == 'P') act(MP); if (w == 'Q') act(MM); if (w == 'L') act(MC); } if (mode == PROG) { if (w == VK_F5) act(RHEX); if (w == VK_F6) act(RDEC); if (w == VK_F7) act(ROCT); if (w == VK_F8) act(RBIN); } return 0; }
    case WM_SYSKEYDOWN: if (w >= '1' && w <= '5') { setMode(int(w - '1')); redraw(); return 0; } break;
    case WM_SYSCHAR: if (w >= '1' && w <= '5') return 0; break;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int show) {
  ULONG_PTR tk; GdiplusStartupInput si; GdiplusStartup(&tk, &si, 0); INITCOMMONCONTROLSEX ic = {sizeof ic, ICC_DATE_CLASSES}; InitCommonControlsEx(&ic);
  wchar_t b[8]; if (GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SDECIMAL, b, 8)) DEC_ = b[0]; if (GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_STHOUSAND, b, 8) && b[0]) THO = b[0];
  GetLocalTime(&dA); dA.wHour = 12; dB = dA; colors();
  WNDCLASSEXW c = {sizeof c, CS_DBLCLKS, Proc, 0, 0, hi, LoadIconW(hi, MAKEINTRESOURCEW(1)), LoadCursorW(0, IDC_ARROW), 0, 0, L"Calc67", LoadIconW(hi, MAKEINTRESOURCEW(1))}; RegisterClassExW(&c); c.lpfnWndProc = CalProc; c.lpszClassName = L"CalPop67"; c.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); RegisterClassExW(&c);
  dpi = GetDpiForSystem() / 96.0; hw = CreateWindowExW(0, L"Calc67", L"Calculator", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, (int)S(336), (int)S(548), 0, 0, hi, 0); double d2 = GetDpiForWindow(hw) / 96.0; if (d2 > 0 && d2 != dpi) { dpi = d2; SetWindowPos(hw, 0, 0, 0, (int)S(336), (int)S(548), SWP_NOMOVE | SWP_NOZORDER); }
  applyTheme(); ShowWindow(hw, show); MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0;
}
