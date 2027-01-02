#pragma once
#include <windows.h>

inline int printLicenses() {
  HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(601), MAKEINTRESOURCEW(10));
  if (!res) return 1;
  auto data = LockResource(LoadResource(nullptr, res));
  DWORD length = SizeofResource(nullptr, res), written = 0;
  HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
  if (GetFileType(out) == FILE_TYPE_UNKNOWN && AttachConsole(ATTACH_PARENT_PROCESS))
    out = GetStdHandle(STD_OUTPUT_HANDLE);
  return data && length && WriteFile(out, data, length, &written, nullptr)
         && written == length ? 0 : 1;
}
