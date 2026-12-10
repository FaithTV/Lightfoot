#include "scenes.hpp"
#include "controls.hpp"
#include "game_parameters.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "settings.hpp"
#include <algorithm>
#include <iterator>

using param = Parameters;

namespace {
const sf::Color selected_colour = param::thief_colour;
const sf::Color normal_colour(200, 200, 210);
const sf::Color dim_colour(120, 120, 130);
constexpr float rebind_timeout = 6.f; // seconds before waiting for a new binding gives up

const char *mode_names[] = {"Windowed", "Fullscreen", "Borderless"};

// Sizes worth offering: common 16:9 ones plus whatever the screen says it can
// do full screen, but never bigger than the desktop.
std::vector<sf::Vector2u> list_resolutions() {
  const sf::VideoMode desktop = GameSystem::get_desktop_mode();
  std::vector<sf::Vector2u> list = {{1280, 720}, {1366, 768}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}};
  for (const auto &mode : sf::VideoMode::getFullscreenModes())
    if (mode.width >= 1024 && mode.height >= 576)
      list.push_back({mode.width, mode.height});
  list.erase(std::remove_if(list.begin(), list.end(),
                            [&](const sf::Vector2u &r) { return r.x > desktop.width || r.y > desktop.height; }),
             list.end());
  std::sort(list.begin(), list.end(), [](const sf::Vector2u &a, const sf::Vector2u &b) {
    return a.x != b.x ? a.x < b.x : a.y < b.y;
  });
  list.erase(std::unique(list.begin(), list.end()), list.end());
  if (list.empty())
    list.push_back({desktop.width, desktop.height});
  return list;
}

std::string size_text(const sf::Vector2u &r) { return std::to_string(r.x) + " x " + std::to_string(r.y); }
}

void OptionsScene::load() {
  _title.setFont(*Resources::get<sf::Font>(param::font_path));
  _title.setCharacterSize(48);
  _title.setFillColor(param::thief_colour);
  open(Page::Root);
}

void OptionsScene::open(Page page) {
  _page = page;
  _row = 0;
  _column = 0;
  _waiting = false;
  _message.clear();
  if (page == Page::Graphics) {
    // Start the choices from what's in use now.
    const VideoSettings &video = GameSystem::get_video();
    _resolutions = list_resolutions();
    const sf::Vector2u now(video.width, video.height);
    auto it = std::find(_resolutions.begin(), _resolutions.end(), now);
    if (it == _resolutions.end()) {
      _resolutions.push_back(now);
      it = _resolutions.end() - 1;
    }
    _resolution = static_cast<size_t>(it - _resolutions.begin());
    _window_mode = static_cast<int>(video.mode);
  }
}

void OptionsScene::update(const float &dt) {
  switch (_page) {
  case Page::Root: update_root(); break;
  case Page::Graphics: update_graphics(); break;
  case Page::Controls: update_controls(dt); break;
  }
  build();
  Scene::update(dt);
}

void OptionsScene::update_root() {
  const size_t rows = 3; // Graphics, Controls, Back
  if (Controls::pressed(Action::MenuUp))
    _row = (_row + rows - 1) % rows;
  else if (Controls::pressed(Action::MenuDown))
    _row = (_row + 1) % rows;
  else if (Controls::pressed(Action::Back) || (Controls::pressed(Action::Confirm) && _row == 2))
    GameSystem::set_active_scene(Scenes::menu);
  else if (Controls::pressed(Action::Confirm))
    open(_row == 0 ? Page::Graphics : Page::Controls);
}

void OptionsScene::update_graphics() {
  const size_t rows = 4; // Resolution, Window mode, Apply, Back
  if (Controls::pressed(Action::MenuUp)) {
    _row = (_row + rows - 1) % rows;
  } else if (Controls::pressed(Action::MenuDown)) {
    _row = (_row + 1) % rows;
  } else if (Controls::pressed(Action::MenuLeft) || Controls::pressed(Action::MenuRight)) {
    const int step = Controls::pressed(Action::MenuRight) ? 1 : -1;
    if (_row == 0) {
      const int n = static_cast<int>(_resolutions.size());
      _resolution = static_cast<size_t>((static_cast<int>(_resolution) + step + n) % n);
    } else if (_row == 1) {
      _window_mode = (_window_mode + step + 3) % 3;
    }
    _message.clear();
  } else if (Controls::pressed(Action::Back) || (Controls::pressed(Action::Confirm) && _row == 3)) {
    open(Page::Root);
  } else if (Controls::pressed(Action::Confirm) && _row == 2) {
    VideoSettings video;
    video.width = _resolutions[_resolution].x;
    video.height = _resolutions[_resolution].y;
    video.mode = static_cast<VideoSettings::WindowMode>(_window_mode);
    GameSystem::set_video(video); // the window is rebuilt at the start of next frame
    Settings::save();
    _message = "Applied and saved.";
  }
}

void OptionsScene::update_controls(float dt) {
  const size_t actions = std::size(Controls::remappable);
  const size_t rows = actions + 2; // every action, then Reset to defaults, then Back

  if (_waiting) {
    const bool pad = _column == 1;
    _wait_time += dt;
    // Esc always cancels (so it can't be bound in the keyboard column).
    if (Input::key_pressed(sf::Keyboard::Escape) || _wait_time > rebind_timeout) {
      _waiting = false;
      _message = "Cancelled.";
      return;
    }
    const Input::Bind b = Input::any_pressed(pad);
    if (b.type == Input::Bind::Type::None)
      return;
    const Action action = Controls::remappable[_row];
    Controls::set_binding(action, pad, b);
    Settings::save();
    _waiting = false;
    _message = Controls::action_name(action) + " is now " + Controls::bind_name(b) + ".";
    return;
  }

  if (Controls::pressed(Action::MenuUp)) {
    _row = (_row + rows - 1) % rows;
  } else if (Controls::pressed(Action::MenuDown)) {
    _row = (_row + 1) % rows;
  } else if (Controls::pressed(Action::MenuLeft) || Controls::pressed(Action::MenuRight)) {
    _column = 1 - _column;
  } else if (Controls::pressed(Action::Back) || (Controls::pressed(Action::Confirm) && _row == rows - 1)) {
    open(Page::Root);
  } else if (Controls::pressed(Action::Confirm) && _row == actions) {
    Controls::reset_bindings();
    Settings::save();
    _message = "Controls reset to the defaults.";
  } else if (Controls::pressed(Action::Confirm)) {
    if (_column == 1 && !Input::pad_connected()) {
      _message = "No controller found. Plug one in first.";
      return;
    }
    _waiting = true;
    _wait_time = 0.f;
  }
}

sf::Text &OptionsScene::add_text(const std::string &text, float x, float y, unsigned size, sf::Color colour,
                                 bool centred) {
  _texts.emplace_back(text, *Resources::get<sf::Font>(param::font_path), size);
  sf::Text &t = _texts.back();
  t.setFillColor(colour);
  const sf::FloatRect b = t.getLocalBounds();
  t.setOrigin(centred ? b.left + b.width / 2.f : b.left, b.top);
  t.setPosition(x, y);
  return t;
}

void OptionsScene::build() {
  _texts.clear();
  _texts.reserve(64); // render() keeps pointers, so don't let it reallocate mid-frame
  const float cx = param::game_width / 2.f;
  auto row_colour = [&](size_t row) { return row == _row ? selected_colour : normal_colour; };
  auto marked = [&](const std::string &s, bool on) { return on ? "> " + s + " <" : s; };

  if (_page == Page::Root) {
    _title.setString("OPTIONS");
    const char *items[] = {"Graphics", "Controls", "Back"};
    for (size_t i = 0; i < 3; ++i)
      add_text(marked(items[i], i == _row), cx, 300.f + 50.f * i, 32, row_colour(i), true);
    add_text("Up/Down - choose    Enter - select    Esc - back", cx, 620.f, 20, dim_colour, true);
  } else if (_page == Page::Graphics) {
    _title.setString("GRAPHICS");
    const bool borderless = _window_mode == static_cast<int>(VideoSettings::WindowMode::Borderless);
    const std::string res = borderless ? "Desktop size" : size_text(_resolutions[_resolution]);
    add_text("Resolution", 380.f, 260.f, 28, row_colour(0), false);
    add_text(marked("< " + res + " >", _row == 0), 860.f, 260.f, 28, borderless ? dim_colour : row_colour(0), true);
    add_text("Window mode", 380.f, 320.f, 28, row_colour(1), false);
    add_text(marked(std::string("< ") + mode_names[_window_mode] + " >", _row == 1), 860.f, 320.f, 28, row_colour(1), true);
    add_text(marked("Apply", _row == 2), cx, 410.f, 30, row_colour(2), true);
    add_text(marked("Back", _row == 3), cx, 460.f, 30, row_colour(3), true);
    add_text("Left/Right - change    Enter - select    Esc - back", cx, 620.f, 20, dim_colour, true);
  } else {
    _title.setString("CONTROLS");
    const size_t actions = std::size(Controls::remappable);
    const float top = 160.f, step = 32.f;
    add_text("Keyboard / mouse", 640.f, top - 40.f, 20, dim_colour, true);
    add_text(Input::pad_connected() ? "Controller" : "Controller (none found)", 960.f, top - 40.f, 20, dim_colour, true);
    for (size_t i = 0; i < actions; ++i) {
      const Action a = Controls::remappable[i];
      const float y = top + step * i;
      add_text(Controls::action_name(a), 170.f, y, 22, row_colour(i), false);
      for (int col = 0; col < 2; ++col) {
        const bool here = i == _row && col == _column;
        std::string text = here && _waiting ? "press..." : Controls::bind_name(Controls::get_binding(a, col == 1));
        add_text(marked(text, here), col == 0 ? 640.f : 960.f, y, 22, here ? selected_colour : normal_colour, true);
      }
    }
    const float y = top + step * actions + 16.f;
    add_text(marked("Reset to defaults", _row == actions), cx, y, 24, row_colour(actions), true);
    add_text(marked("Back", _row == actions + 1), cx, y + 38.f, 24, row_colour(actions + 1), true);
    const std::string help = _waiting ? (_column == 1 ? "Press a button or push a stick/trigger on the controller.  Esc - cancel"
                                                      : "Press a key or mouse button.  Esc - cancel")
                                      : "Up/Down - action    Left/Right - keyboard or controller    Enter - change    Esc - back";
    add_text(help, cx, 650.f, 18, dim_colour, true);
  }
  if (!_message.empty())
    add_text(_message, cx, _page == Page::Controls ? 610.f : 540.f, 20, sf::Color(225, 225, 160), true);

  const sf::FloatRect b = _title.getLocalBounds();
  _title.setOrigin(b.left + b.width / 2.f, b.top);
  _title.setPosition(cx, 50.f);
}

void OptionsScene::render() {
  Renderer::queue(&_title, Renderer::Layer::UI);
  for (const auto &t : _texts)
    Renderer::queue(&t, Renderer::Layer::UI);
  Scene::render();
}
