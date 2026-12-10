#include <iostream>
#include <stdexcept>
#include <string>
#include "game_parameters.hpp"
#include "music.hpp"
#include "platform.hpp"
#include "scenes.hpp"
#include "settings.hpp"

using param = Parameters;

int main() {
  Platform::use_exe_folder(); // resources/ sits next to the exe
  try {
    // GameSystem calls load() on each scene when it becomes active.
    Scenes::menu = std::make_shared<MenuScene>();
    Scenes::level = std::make_shared<LevelScene>();
    Scenes::options = std::make_shared<OptionsScene>();
    Settings::load(); // graphics options and control bindings from last time
    GameSystem::set_active_scene(Scenes::menu);
    GameSystem::start(param::game_width, param::game_height, "Lightfoot",
                      param::time_step, true);
    Music::shutdown(); // let go of the music stream before everything static gets torn down
  } catch (const std::exception &e) {
    Platform::show_error(e.what());
    return 1;
  } catch (const std::string &e) { // LevelSystem throws std::string
    Platform::show_error(e);
    return 1;
  }
  return 0;
}
