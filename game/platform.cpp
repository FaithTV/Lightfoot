#include "platform.hpp"
#include <iostream>
#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#endif

namespace fs = std::filesystem;

void Platform::use_exe_folder() {
#ifdef _WIN32
  wchar_t path[MAX_PATH];
  const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
  if (length == 0 || length == MAX_PATH)
    return;
  std::error_code ec;
  fs::current_path(fs::path(path).parent_path(), ec);
#endif
}

fs::path Platform::save_file(const std::string &name) {
  static const fs::path folder = [] {
#ifdef _WIN32
    PWSTR appdata = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appdata))) {
      fs::path dir = fs::path(appdata) / "Lightfoot";
      CoTaskMemFree(appdata);
      std::error_code ec;
      fs::create_directories(dir, ec);
      if (!ec)
        return dir;
    }
#endif
    return fs::path("."); // somewhere at least
  }();
  return folder / name;
}

void Platform::show_error(const std::string &message) {
  std::cerr << "Fatal error: " << message << std::endl;
#ifdef _WIN32
  MessageBoxA(nullptr, message.c_str(), "Lightfoot", MB_OK | MB_ICONERROR);
#endif
}
