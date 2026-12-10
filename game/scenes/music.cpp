#include "music.hpp"
#include "game_parameters.hpp"
#include "level_system.hpp"
#include <SFML/Audio.hpp>
#include <iostream>
#include <memory>
#include <sstream>

using param = Parameters;

namespace {
std::unique_ptr<sf::Music> track; // made the first time it's needed, freed by shutdown()
std::string current;
bool ducked = false;

void apply_volume() {
  if (track)
    track->setVolume(param::music_volume * (ducked ? param::music_duck : 1.f));
}
}

void Music::play(const std::string &path) {
  if (path == current && track && track->getStatus() == sf::Music::Playing)
    return; // already playing, so leave it be
  if (!track)
    track = std::make_unique<sf::Music>();
  track->stop();
  current.clear();
  if (!track->openFromFile(path)) {
    std::cerr << "Music: can't open " << path << "\n";
    return;
  }
  current = path;
  track->setLoop(true);
  apply_volume();
  track->play();
}

void Music::stop() {
  if (track)
    track->stop();
  current.clear();
}

void Music::set_ducked(bool d) {
  ducked = d;
  apply_volume();
}

void Music::shutdown() {
  track.reset();
  current.clear();
}

std::string Music::for_current_level() {
  for (const auto &line : LevelSystem::get_metadata()) {
    std::istringstream in(line);
    std::string key, name;
    in >> key >> name;
    if (key == "music:" && !name.empty())
      return "resources/music/" + name + ".ogg";
  }
  return param::default_music;
}
