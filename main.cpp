#define NOMINMAX
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>
#include <windows.h>

#include <commdlg.h>
#include <windowsx.h>
#include "licenses/notices.h"
using std::vector;
using std::string;
using std::wstring;
using std::min;
using std::max;
using std::clamp;
using std::to_wstring;
using std::error_code;
using std::isfinite;
namespace fs = std::filesystem;
struct Sample {
  long long time;
  float value[3];
};
vector<Sample> data;
vector<wstring> names;
fs::path folder, file;
HWND win, box[3], rangeBox;
HFONT font;
int col[3] = {}, span = 900, hover = -1, drag = -1;
long long endTime = 0, anchor = 0, pos = 0;
char sep = ',';
string pending;
const int leftX = 94;
int rightX, top[3], height;
COLORREF colors[] = {RGB(48, 221, 192), RGB(255, 185, 87), RGB(120, 169, 255)};
const COLORREF ink = RGB(229, 236, 247), muted = RGB(155, 173, 196),
               grid = RGB(45, 60, 78);
wstring wide(string s) {
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), s.size(), nullptr, 0);
  wstring w(n, 0);
  MultiByteToWideChar(CP_UTF8, 0, s.data(), s.size(), w.data(), n);
  return w;
}
void header(const string &s) {
  sep = s.find(';') < s.find(',') ? ';' : ',';
  string field;
  bool quote = false;
  for (char c : s + sep) {
    if (c == '"')
      quote = !quote;
    else if (c == sep && !quote) {
      names.push_back(wide(field));
      field.clear();
    } else if (c != '\r')
      field += c;
  }
  const wchar_t *preset[] = {L"Package CPU [", L"Vcore [",
                             L"Temperatura GPU ["};
  for (int j = 0; j < 3; j++) {
    SendMessage(box[j], WM_SETREDRAW, FALSE, 0);
    SendMessage(box[j], CB_RESETCONTENT, 0, 0);
    col[j] = 2;
    for (int k = 2; k < (int)names.size(); k++) {
      wstring label = to_wstring(k - 1) + L"   " + names[k];
      SendMessage(box[j], CB_ADDSTRING, 0, (LPARAM)label.c_str());
      if (names[k].find(preset[j]) == 0)
        col[j] = k;
    }
    SendMessage(box[j], CB_SETCURSEL, col[j] - 2, 0);
    SendMessage(box[j], WM_SETREDRAW, TRUE, 0);
    InvalidateRect(box[j], nullptr, TRUE);
  }
}
void row(string &s) {
  if (s.empty())
    return;
  if (names.empty()) {
    header(s);
    return;
  }
  if (!isdigit((unsigned char)s[0]))
    return;
  int d, m, y, h, i, t, ms = 0;
  if (sscanf(s.c_str(), "%d.%d.%d%*c%d:%d:%d.%d", &d, &m, &y, &h, &i, &t, &ms) <
      6)
    return;
  SYSTEMTIME st = {(WORD)y, (WORD)m, 0,       (WORD)d,
                   (WORD)h, (WORD)i, (WORD)t, (WORD)ms};
  FILETIME ft;
  if (!SystemTimeToFileTime(&st, &ft))
    return;
  Sample a{
      ((static_cast<long long>(ft.dwHighDateTime) << 32) + ft.dwLowDateTime) /
          10000,
      {NAN, NAN, NAN}};
  if (!data.empty() && a.time < data.back().time)
    return;
  auto p = s.c_str();
  int last = max({col[0], col[1], col[2]});
  for (int k = 0; k <= last; k++) {
    const char *q = strchr(p, sep);
    if (k == col[0] || k == col[1] || k == col[2]) {
      string v(p, q ? q - p : strlen(p));
      replace(v.begin(), v.end(), ',', '.');
      v.erase(remove(v.begin(), v.end(), '"'), v.end());
      char *tail;
      float f = strtof(v.c_str(), &tail);
      if (tail == v.c_str())
        f = v == "No" ? 0 : v == "Yes" || v == "Sì" ? 1 : NAN;
      for (int j = 0; j < 3; j++)
        if (k == col[j])
          a.value[j] = f;
    }
    if (!q)
      break;
    p = q + 1;
  }
  data.push_back(a);
}
void refresh() {
  if (file.empty()) {
    error_code ec;
    for (auto &e : fs::directory_iterator(folder, ec))
      if (e.path().extension() == L".csv" && e.path() > file)
        file = e.path();
    if (file.empty())
      return;
  }
  HANDLE f = CreateFileW(file.c_str(), GENERIC_READ,
                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         nullptr, OPEN_EXISTING, 0, nullptr);
  if (f == INVALID_HANDLE_VALUE) {
    SetWindowText(win, L"HwInfoGraph  |  CSV non accessibile");
    return;
  }
  LARGE_INTEGER size{};
  GetFileSizeEx(f, &size);
  if (size.QuadPart < pos) {
    data.clear();
    names.clear();
    pos = endTime = 0;
    pending.clear();
  }
  LARGE_INTEGER offset;
  offset.QuadPart = pos;
  SetFilePointerEx(f, offset, nullptr, FILE_BEGIN);
  char buf[65536];
  DWORD n;
  // Bound work per tick even while loading an old recording.
  for (int block = 0;
       block < 128 && ReadFile(f, buf, sizeof buf, &n, nullptr) && n; block++) {
    pos += n;
    pending.append(buf, n);
    size_t start = 0, e;
    while ((e = pending.find('\n', start)) != string::npos) {
      string s = pending.substr(start, e - start);
      row(s);
      start = e + 1;
    }
    pending.erase(0, start);
    if (pending.size() > 1048576) {
      pending.clear();
      break;
    }
  }
  CloseHandle(f);
  SetWindowText(win, (L"HwInfoGraph   |   " + file.filename().wstring() +
                      L"   |   " + to_wstring(data.size()) + L" campioni")
                         .c_str());
  InvalidateRect(win, nullptr, FALSE);
}
long long finish() {
  return endTime ? endTime : data.empty() ? 0 : data.back().time;
}
void seek(long long t) {
  if (data.empty())
    return;
  endTime = min(data.back().time, max(data.front().time + span * 1000LL, t));
  if (endTime >= data.back().time)
    endTime = 0;
  InvalidateRect(win, nullptr, FALSE);
}
wstring stamp(long long t) {
  t *= 10000;
  FILETIME ft{DWORD(t), DWORD(t >> 32)};
  SYSTEMTIME s{};
  FileTimeToSystemTime(&ft, &s);
  wchar_t b[48];
  swprintf(b, 48, L"%02d/%02d  %02d:%02d:%02d", s.wDay, s.wMonth, s.wHour,
           s.wMinute, s.wSecond);
  return b;
}
wstring num(float x) {
  if (!isfinite(x))
    return L"—";
  wchar_t b[60];
  swprintf(b, 60, L"%.6g", x);
  return b;
}
void paint() {
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(win, &ps);
  RECT r;
  GetClientRect(win, &r);
  HDC g = CreateCompatibleDC(dc);
  auto bitmap = CreateCompatibleBitmap(dc, r.right, r.bottom);
  auto old = SelectObject(g, bitmap);
  SelectObject(g, font);
  SetBkMode(g, TRANSPARENT);
  auto brush = CreateSolidBrush(RGB(16, 24, 36));
  FillRect(g, &r, brush);
  DeleteObject(brush);
  SelectObject(g, GetStockObject(DC_PEN));
  auto line = [&](int x, int y, int u, int v, COLORREF c) {
    SetDCPenColor(g, c);
    MoveToEx(g, x, y, nullptr);
    LineTo(g, u, v);
  };
  auto text = [&](int x, int y, wstring s, COLORREF c) {
    SetTextColor(g, c);
    TextOutW(g, x, y, s.data(), s.size());
  };
  if (data.empty())
    text(18, 54,
         L"Apri un CSV di HWiNFO oppure avvia la registrazione nella cartella "
         L"logs.",
         ink);
  else {
    long long end = finish(), begin = end - span * 1000LL;
    auto lower = [](long long t) {
      return lower_bound(
          data.begin(), data.end(), t,
          [](const Sample &a, long long b) { return a.time < b; });
    };
    auto first = lower(begin), last = lower(end + 1);
    int width = max(1, rightX - leftX);
    auto point = last;
    if (first != last) {
      point = last - 1;
      if (hover >= leftX && hover <= rightX) {
        auto target = begin + (end - begin) * (hover - leftX) / width;
        auto it = lower(target);
        if (it < last)
          point = it;
        if (point > first &&
            abs((point - 1)->time - target) < abs(point->time - target))
          --point;
      }
    }
    text(18, 55, endTime ? L"STORICO" : L"ULTIMI DATI", colors[0]);
    text(145, 55, L"Ultimo campione: " + stamp(data.back().time), ink);
    if (point != last)
      text(485, 55, L"Cursore: " + stamp(point->time), muted);
    for (int j = 0; j < 3; j++) {
      int y = top[j] + 35, bottom = y + height - 55;
      float lo = INFINITY, hi = -INFINITY;
      for (auto it = first; it != last; ++it) {
        float v = it->value[j];
        if (isfinite(v)) {
          lo = min(lo, v);
          hi = max(hi, v);
        }
      }
      if (!isfinite(lo)) {
        text(465, top[j], L"Nessun valore nell’intervallo", muted);
        continue;
      }
      text(465, top[j],
           num(point->value[j]) + L"      min  " + num(lo) + L"      max  " +
               num(hi),
           colors[j]);
      if (hi == lo) {
        lo -= 0.5;
        hi += 0.5;
      }
      for (int k = 0; k <= 2; k++) {
        int yy = y + (bottom - y) * k / 2;
        line(leftX, yy, rightX, yy, grid);
        text(12, yy - 9, num(hi - (hi - lo) * k / 2), muted);
      }
      int prev = -1, py = 0;
      long long pt = 0;
      for (auto it = first; it != last; ++it) {
        float v = it->value[j];
        if (!isfinite(v)) {
          prev = -1;
          continue;
        }
        int x = leftX + (it->time - begin) * width / (end - begin);
        int yy = bottom - int((v - lo) / (hi - lo) * (bottom - y));
        if (prev >= 0 && it->time - pt < 10000)
          line(prev, py, x, yy, colors[j]);
        else
          line(x - 1, yy, x + 2, yy, colors[j]);
        if (it == point)
          line(x, y, x, bottom, muted);
        prev = x;
        py = yy;
        pt = it->time;
      }
    }
    text(leftX, r.bottom - 35, stamp(begin), muted);
    text(rightX - 145, r.bottom - 35, stamp(end), muted);
    text(r.right / 2 - 160, r.bottom - 35,
         L"Rotella: zoom   •   Trascina: cronologia", muted);
  }
  BitBlt(dc, 0, 0, r.right, r.bottom, g, 0, 0, SRCCOPY);
  SelectObject(g, old);
  DeleteObject(bitmap);
  DeleteDC(g);
  EndPaint(win, &ps);
}
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
  switch (msg) {
  case WM_CREATE: {
    win = h;
    font = CreateFontW(-17, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                       CLEARTYPE_QUALITY, 0, L"Segoe UI");
    auto control = [&](int id, int x, int width, const wchar_t *label) {
      HWND a = CreateWindow(label ? L"BUTTON" : L"COMBOBOX", label,
                            WS_VISIBLE | WS_CHILD | WS_TABSTOP |
                                (label ? 0 : CBS_DROPDOWNLIST | WS_VSCROLL),
                            x, 12, width, label ? 31 : 400, h,
                            (HMENU)(INT_PTR)id, nullptr, nullptr);
      SendMessage(a, WM_SETFONT, (WPARAM)font, TRUE);
      return a;
    };
    control(1, 16, 130, L"Apri CSV…");
    control(2, 155, 130, L"Ultimi dati");
    rangeBox = control(3, 295, 140, nullptr);
    for (auto label : {L"1 minuto", L"5 minuti", L"15 minuti", L"1 ora",
                       L"6 ore", L"24 ore"})
      SendMessage(rangeBox, CB_ADDSTRING, 0, (LPARAM)label);
    SendMessage(rangeBox, CB_SETCURSEL, 2, 0);
    for (int j = 0; j < 3; j++) {
      box[j] = control(10 + j, 16, 430, nullptr);
      SendMessage(box[j], CB_SETDROPPEDWIDTH, 750, 0);
    }
    SetTimer(h, 1, 2000, nullptr);
    return 0;
  }
  case WM_SIZE:
    if (w != SIZE_MINIMIZED) {
      rightX = LOWORD(l) - 24;
      height = (HIWORD(l) - 125) / 3;
      for (int j = 0; j < 3; j++) {
        top[j] = 84 + j * height;
        MoveWindow(box[j], 16, top[j], 430, 420, TRUE);
      }
      InvalidateRect(h, nullptr, FALSE);
    }
    return 0;
  case WM_GETMINMAXINFO:
    ((MINMAXINFO *)l)->ptMinTrackSize = {900, 610};
    return 0;
  case WM_TIMER:
    if (!IsIconic(h))
      refresh();
    return 0;
  case WM_COMMAND: {
    int id = LOWORD(w);
    if (id == 1) {
      wchar_t path[4096] = {};
      OPENFILENAME of{};
      of.lStructSize = sizeof of;
      of.hwndOwner = h;
      of.lpstrFile = path;
      of.nMaxFile = 4096;
      of.lpstrInitialDir = folder.c_str();
      of.lpstrFilter = L"CSV HWiNFO\0*.csv\0";
      of.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
      if (!GetOpenFileName(&of))
        return 0;
      file = path;
      names.clear();
      endTime = 0;
    } else if (id == 2) {
      endTime = 0;
      refresh();
      return 0;
    } else if (HIWORD(w) != CBN_SELCHANGE)
      return 0;
    else if (id == 3) {
      int ranges[] = {60, 300, 900, 3600, 21600, 86400};
      span = ranges[SendMessage(rangeBox, CB_GETCURSEL, 0, 0)];
      seek(finish());
      return 0;
    } else if (id >= 10 && id < 13)
      col[id - 10] = 2 + SendMessage(box[id - 10], CB_GETCURSEL, 0, 0);
    else
      return 0;
    pos = 0;
    pending.clear();
    data.clear();
    refresh();
    return 0;
  }
  case WM_MOUSEWHEEL: {
    int i = SendMessage(rangeBox, CB_GETCURSEL, 0, 0);
    SendMessage(rangeBox, CB_SETCURSEL,
                clamp(i + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1), 0, 5), 0);
    SendMessage(h, WM_COMMAND, MAKEWPARAM(3, CBN_SELCHANGE), 0);
    return 0;
  }
  case WM_LBUTTONDOWN:
    drag = GET_X_LPARAM(l);
    anchor = finish();
    SetCapture(h);
    return 0;
  case WM_CAPTURECHANGED:
  case WM_LBUTTONUP:
    drag = -1;
    if (GetCapture() == h)
      ReleaseCapture();
    return 0;
  case WM_MOUSEMOVE: {
    hover = GET_X_LPARAM(l);
    TRACKMOUSEEVENT tr{sizeof tr, TME_LEAVE, h, 0};
    TrackMouseEvent(&tr);
    if (drag >= 0)
      seek(anchor + (drag - hover) * 1000LL * span / max(1, rightX - leftX));
    else
      InvalidateRect(h, nullptr, FALSE);
    return 0;
  }
  case WM_MOUSELEAVE:
    hover = -1;
    InvalidateRect(h, nullptr, FALSE);
    return 0;
  case WM_PAINT:
    paint();
    return 0;
  case WM_DESTROY:
    DeleteObject(font);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(h, msg, w, l);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR args, int show) {
  if (!wcscmp(args, L"--licenses")) return printLicenses();
  wchar_t path[4096];
  GetModuleFileName(nullptr, path, 4096);
  folder = fs::path(path).parent_path() / L"logs";
  WNDCLASS wc{};
  wc.hInstance = inst;
  wc.lpfnWndProc = proc;
  wc.lpszClassName = L"HwInfoGraph";
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  RegisterClass(&wc);
  HWND h = CreateWindow(
      wc.lpszClassName, L"HwInfoGraph", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
      CW_USEDEFAULT, CW_USEDEFAULT, 1060, 730, nullptr, nullptr, inst, nullptr);
  if (!h)
    return 1;
  refresh();
  ShowWindow(h, show);
  MSG msg;
  while (GetMessage(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }
  return 0;
}
