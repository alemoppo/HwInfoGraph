#define NOMINMAX
#include <cwchar>
#include <windows.h>
#include "licenses/notices.h"

// HWiNFO 8.70, Italian UI. Never send input to the foreground window.
static DWORD pid;
static HWND sensor, dialog, edit;
static wchar_t expected[MAX_PATH];
static bool caption(HWND h, const wchar_t *s) {
  wchar_t buf[MAX_PATH]{};
  DWORD_PTR count = 0;
  return h &&
         SendMessageTimeoutW(h, WM_GETTEXT, MAX_PATH, (LPARAM)buf,
                             SMTO_ABORTIFHUNG | SMTO_BLOCK, 500, &count) &&
         (!wcscmp(buf, s) || (!wcscmp(s,L"Salva") && !wcscmp(buf,L"&Salva")));
}
static bool cls(HWND h, const wchar_t *name) {
  wchar_t buf[64]{};
  return GetClassNameW(h, buf, 64) && !_wcsicmp(buf, name);
}
static bool same(HWND h) {
  DWORD id = 0;
  GetWindowThreadProcessId(h, &id);
  return id && id == pid;
}
static BOOL CALLBACK findWindow(HWND h, LPARAM saving) {
  if (!cls(h, L"#32770") || !IsWindowVisible(h))
    return TRUE;
  wchar_t title[200]{};
  GetWindowTextW(h, title, 200);
  if (saving) {
    if (same(h) && !wcscmp(title, L"Salva con nome") &&
        caption(GetDlgItem(h, IDOK), L"Salva")) {
      dialog = h;
      return FALSE;
    }
    return TRUE;
  }
  if (!wcsstr(title, L"Stato sensori") || !GetDlgItem(h, 1437))
    return TRUE;
  DWORD id = 0;
  GetWindowThreadProcessId(h, &id);
  HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id);
  if (!p)
    return TRUE;
  wchar_t path[MAX_PATH]{};
  DWORD len = MAX_PATH;
  bool ok =
      QueryFullProcessImageNameW(p, 0, path, &len) && !_wcsicmp(path, expected);
  CloseHandle(p);
  if (ok) {
    sensor = h;
    pid = id;
    return FALSE;
  }
  return TRUE;
}
static BOOL CALLBACK findEdit(HWND h, LPARAM) {
  if (same(h) && GetDlgCtrlID(h) == 1001 && cls(h, L"Edit") &&
      IsWindowVisible(h)) {
    edit = h;
    return FALSE;
  }
  return TRUE;
}
static bool click(HWND h, const wchar_t *label) {
  return same(h) && cls(h, L"Button") && IsWindowEnabled(h) &&
         caption(h, label) && PostMessageW(h, BM_CLICK, 0, 0);
}
int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR directory, int) {
  if (!wcscmp(directory, L"--licenses")) return printLicenses();
  if (!directory || !*directory || wcslen(directory) > 200)
    return 2;
  wchar_t program[MAX_PATH]{};
  if (!GetEnvironmentVariableW(L"ProgramW6432", program, MAX_PATH))
    return 2;
  swprintf(expected, MAX_PATH, L"%ls\\HWiNFO64\\HWiNFO64.EXE", program);
  HWND button = nullptr;
  for (int n = 0; n < 150; n++) {
    sensor = nullptr;
    EnumWindows(findWindow, 0);
    if (sensor) {
      button = GetDlgItem(sensor, 1437);
      if (caption(button, L"Arresta registrazione"))
        return 0;
      if (IsWindowEnabled(sensor) && IsWindowEnabled(button) &&
          caption(button, L"Avvia registrazione"))
        break;
    }
    button = nullptr;
    Sleep(1000);
  }
  if (!button)
    return 10;
  SYSTEMTIME t;
  GetLocalTime(&t);
  wchar_t file[MAX_PATH]{};
  swprintf(file, MAX_PATH, L"%ls\\%04u-%02u-%02u_%02u%02u%02u.csv", directory,
           t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
  DWORD attr = GetFileAttributesW(directory);
  if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY) ||
      GetFileAttributesW(file) != INVALID_FILE_ATTRIBUTES)
    return 11;
  EnumWindows(findWindow, 1);
  if (dialog || !click(button, L"Avvia registrazione"))
    return 12;
  for (int n = 0; n < 80 && !edit; n++) {
    Sleep(200);
    EnumWindows(findWindow, 1);
    if (dialog)
      EnumChildWindows(dialog, findEdit, 0);
  }
  DWORD_PTR result = 0;
  if (!edit || !same(edit) || !IsChild(dialog, edit) ||
      !SendMessageTimeoutW(edit, WM_SETTEXT, 0, (LPARAM)file, SMTO_ABORTIFHUNG,
                           1500, &result) ||
      !result || !caption(edit, file) ||
      !click(GetDlgItem(dialog, IDOK), L"Salva"))
    return 13;
  WIN32_FILE_ATTRIBUTE_DATA a{};
  DWORD initial = 0;
  for (int n = 0; n < 45; n++) {
    Sleep(1000);
    if (GetFileAttributesExW(file, GetFileExInfoStandard, &a) &&
        a.nFileSizeLow) {
      if (initial && a.nFileSizeLow > initial &&
          caption(button, L"Arresta registrazione"))
        return 0;
      initial = a.nFileSizeLow;
    }
  }
  return 14;
}
