#include "scenes.hpp"
#include "controls.hpp"
#include "game_parameters.hpp"
#include "renderer.hpp"
#include "music.hpp"
#include "resources.hpp"
#include "score.hpp"
#include <algorithm>
#include <iterator>

using param = Parameters;

std::shared_ptr<MenuScene> Scenes::menu;
std::shared_ptr<LevelScene> Scenes::level;
std::shared_ptr<OptionsScene> Scenes::options;

void Scenes::start_level(const std::string &path) {
  level->set_level(path);
  if (GameSystem::get_active_scene() == level)
    GameSystem::reload_active_scene();
  else
    GameSystem::set_active_scene(level);
}

namespace {
void centre_text(sf::Text &t, float y) {
  sf::FloatRect b = t.getLocalBounds();
  t.setOrigin(b.left + b.width / 2.f, b.top);
  t.setPosition(param::game_width / 2.f, y);
}
}

void MenuScene::load() {
  auto font = Resources::get<sf::Font>(param::font_path);
  _title.setFont(*font);
  _title.setCharacterSize(72);
  _title.setFillColor(param::thief_colour);
  _title.setString("LIGHTFOOT");
  centre_text(_title, 200.f);

  _items_top = 340.f;
  build_page();

  _prompt.setFont(*font);
  _prompt.setCharacterSize(20);
  _prompt.setFillColor(sf::Color(170, 170, 180));
  _prompt.setString("Up/Down - choose    Enter - select    Esc - back / quit");
  centre_text(_prompt, 600.f);
  Music::play(param::default_music); // carries on into levels that use the same track
  Music::set_ducked(false);
}

void MenuScene::build_page() {
  const int count = static_cast<int>(std::size(param::levels));
  _groups.clear();
  for (const auto &level : param::levels)
    if (level.group && std::find(_groups.begin(), _groups.end(), level.group) == _groups.end())
      _groups.push_back(level.group);

  _entries.clear();
  if (_group >= 0) {
    for (int i = 0; i < count; ++i)
      if (param::levels[i].group && _groups[_group] == param::levels[i].group)
        _entries.push_back(i);
    _entries.push_back(back);
  } else {
    // Each group's button goes where its first level would be.
    std::vector<std::string> shown;
    for (int i = 0; i < count; ++i) {
      const char *group = param::levels[i].group;
      if (!group) {
        _entries.push_back(i);
      } else if (std::find(shown.begin(), shown.end(), group) == shown.end()) {
        shown.push_back(group);
        const auto at = std::find(_groups.begin(), _groups.end(), group) - _groups.begin();
        _entries.push_back(open_group - static_cast<int>(at));
      }
    }
    _entries.push_back(open_options);
  }
  auto font = Resources::get<sf::Font>(param::font_path);
  _items.assign(_entries.size(), sf::Text());
  for (size_t i = 0; i < _items.size(); ++i) {
    _items[i].setFont(*font);
    _items[i].setCharacterSize(32);
    _items[i].setPosition(0.f, _items_top + 46.f * i);
  }
  if (_selected >= _entries.size())
    _selected = 0;
  refresh_items();
}

void MenuScene::refresh_items() {
  for (size_t i = 0; i < _items.size(); ++i) {
    const bool on = i == _selected;
    const int entry = _entries[i];
    std::string name = entry <= open_group     ? _groups[open_group - entry]
                       : entry == open_options ? "Options"
                       : entry == back         ? "Back"
                                               : param::levels[entry].name;
    if (entry >= 0) { // a level: show its best rating once you've escaped it
      const Score::Best best = Score::best(param::levels[entry].path);
      if (best.points >= 0)
        name += "  [" + best.rating + "]";
    }
    _items[i].setFillColor(on ? param::thief_colour : sf::Color(150, 150, 160));
    _items[i].setString(std::string(on ? "> " : "  ") + name + (on ? " <" : "  "));
    centre_text(_items[i], _items[i].getPosition().y);
  }
}

void MenuScene::update(const float &dt) {
  const size_t count = _entries.size();
  if (Controls::pressed(Action::MenuUp)) {
    _selected = (_selected + count - 1) % count;
    refresh_items();
  } else if (Controls::pressed(Action::MenuDown)) {
    _selected = (_selected + 1) % count;
    refresh_items();
  } else if (Controls::pressed(Action::Confirm)) {
    const int entry = _entries[_selected];
    if (entry == open_options) {
      GameSystem::set_active_scene(Scenes::options);
    } else if (entry <= open_group || entry == back) {
      _group = entry == back ? -1 : open_group - entry;
      _selected = 0;
      build_page();
    } else {
      Scenes::start_level(param::levels[entry].path);
    }
  } else if (Controls::pressed(Action::Back)) {
    if (_group >= 0) { // Esc on a group's page takes you back up
      _group = -1;
      _selected = 0;
      build_page();
    } else {
      GameSystem::quit();
    }
  }
  Scene::update(dt);
}

void MenuScene::render() {
  Renderer::queue(&_title, Renderer::Layer::UI);
  for (const auto &item : _items)
    Renderer::queue(&item, Renderer::Layer::UI);
  Renderer::queue(&_prompt, Renderer::Layer::UI);
  Scene::render();
}
