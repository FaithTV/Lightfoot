#pragma once
#include <filesystem>
#include <string>

// The few things that depend on where and how the game was installed.
namespace Platform {
  // Make the exe's own folder the working directory, so "resources/..." loads
  // whether the game was started from a shortcut, the installer or Explorer.
  void use_exe_folder();

  // Where a save file lives: %APPDATA%\Lightfoot\<name>. The install folder
  // (Program Files) isn't writable, so saves can't go next to the exe. Falls
  // back to the working directory if AppData can't be found or made.
  std::filesystem::path save_file(const std::string &name);

  // Report a fatal error. The release build has no console, so it also shows a
  // message box.
  void show_error(const std::string &message);
}
