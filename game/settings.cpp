#include "settings.hpp"
#include "controls.hpp"
#include "game_system.hpp"
#include "platform.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {
const char *file_name = "settings.cfg"; // in %APPDATA%/Lightfoot (see Platform::save_file)

std::string mode_name(VideoSettings::WindowMode m) {
  switch (m) {
  case VideoSettings::WindowMode::Fullscreen: return "fullscreen";
  case VideoSettings::WindowMode::Borderless: return "borderless";
  default: return "windowed";
  }
}
}

void Settings::load() {
  std::ifstream in(Platform::save_file(file_name));
  if (!in)
    return; // first run: defaults
  VideoSettings video = GameSystem::get_video();
  std::string line;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const size_t eq = line.find('=');
    if (line.empty() || line[0] == '#' || eq == std::string::npos)
      continue;
    const std::string name = line.substr(0, eq), value = line.substr(eq + 1);
    if (name == "resolution") {
      unsigned w = 0, h = 0;
      char x = 0;
      std::istringstream size(value); // "1920x1080"
      if (size >> w >> x >> h && x == 'x' && w >= 640 && h >= 360) {
        video.width = w;
        video.height = h;
      }
    } else if (name == "window") {
      if (value == "fullscreen") video.mode = VideoSettings::WindowMode::Fullscreen;
      else if (value == "borderless") video.mode = VideoSettings::WindowMode::Borderless;
      else video.mode = VideoSettings::WindowMode::Windowed;
    } else if (name.rfind("bind.", 0) == 0) {
      // bind.<action>.keyboard / bind.<action>.controller
      const size_t dot = name.rfind('.');
      const std::string id = name.substr(5, dot - 5), slot = name.substr(dot + 1);
      for (Action a : Controls::remappable)
        if (Controls::action_id(a) == id && (slot == "keyboard" || slot == "controller"))
          Controls::set_binding(a, slot == "controller", Controls::from_text(value));
    }
  }
  GameSystem::set_video(video);
}

void Settings::save() {
  std::ofstream out(Platform::save_file(file_name));
  if (!out) {
    std::cerr << "Couldn't save " << file_name << "\n";
    return;
  }
  const VideoSettings &video = GameSystem::get_video();
  out << "# Lightfoot settings. Delete this file to go back to the defaults.\n";
  out << "resolution=" << video.width << "x" << video.height << "\n";
  out << "window=" << mode_name(video.mode) << "\n";
  for (Action a : Controls::remappable) {
    out << "bind." << Controls::action_id(a) << ".keyboard=" << Controls::to_text(Controls::get_binding(a, false)) << "\n";
    out << "bind." << Controls::action_id(a) << ".controller=" << Controls::to_text(Controls::get_binding(a, true)) << "\n";
  }
}
