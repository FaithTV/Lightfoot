#include "scenes.hpp"
#include "controls.hpp"
#include "game_parameters.hpp"
#include "graphics_cmps.hpp"
#include "carry_cmp.hpp"
#include "camera_cmp.hpp"
#include "alert_icon_cmp.hpp"
#include "coin.hpp"
#include "music.hpp"
#include "noise.hpp"
#include <iterator>
#include "throw_cmp.hpp"
#include "detection_cmp.hpp"
#include "door_cmp.hpp"
#include "footstep_cmp.hpp"
#include "loot.hpp"
#include "guard.hpp"
#include "state_machine.hpp"
#include <algorithm>
#include <iostream>
#include "level_builder.hpp"
#include "level_system.hpp"
#include "physics_cmp.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "thief_cmp.hpp"

using param = Parameters;
using ls = LevelSystem;

void LevelScene::load() {
  // Colours have to be set before the level builds its tile sprites.
  ls::set_color(ls::EMPTY, param::floor_colour);
  ls::set_color(ls::START, param::floor_colour);
  ls::set_color(ls::ENEMY, param::floor_colour);
  ls::set_color(ls::WAYPOINT, param::floor_colour);
  ls::set_color(ls::WALL, param::wall_colour);
  ls::set_color(ls::END, param::exit_colour);
  ls::set_color(ls::LOOT, param::floor_colour); // the loot is drawn as its own entity
  ls::set_color(ls::DOOR, param::floor_colour); // the door panel is drawn as its own entity
  ls::set_color(ls::FUSEBOX, param::fusebox_colour);
  ls::set_color(ls::CAMERA, param::floor_colour); // so is the camera
  ls::set_color(ls::COVER, param::cover_colour);

  Noise::clear();
  ls::load_level(_level_path);

  // Tutorial hints: any "hint: ..." lines in the level file, shown along the bottom.
  std::string hint;
  _par = param::default_par_time;
  for (const auto &line : ls::get_metadata()) {
    if (line.rfind("hint:", 0) == 0) {
      std::string text = line.substr(5);
      text.erase(0, text.find_first_not_of(' '));
      hint += (hint.empty() ? "" : "\n") + text;
    } else if (line.rfind("par:", 0) == 0) {
      try {
        _par = std::stof(line.substr(4)); // seconds
      } catch (...) {
        throw std::string("Bad par time in line: ") + line;
      }
    }
  }
  _run = {};
  _icons_seen.clear();
  _new_best = false;

  // Fit the whole map on screen, under the HUD (and above the hints if there are any).
  const float bottom = hint.empty() ? 0.f : param::hint_height;
  ls::fit_to({static_cast<float>(param::game_width), param::game_height - param::hud_height - bottom},
             {0.f, param::hud_height});
  LevelBuilder::create_wall_colliders();

  const float tile = ls::get_tile_size();

  // --- Thief ---
  _thief = make_entity();
  _thief->set_position(ls::get_start_position());
  auto shape = _thief->add_component<ShapeComponent>();
  shape->set_shape<sf::CircleShape>(param::thief_radius * tile);
  shape->get_shape().setFillColor(param::thief_colour);
  PhysicsComponent::Def body;
  body.shape = PhysicsComponent::Shape::Circle;
  body.size = {param::thief_radius * tile * 2.f, param::thief_radius * tile * 2.f};
  body.category = CollisionBits::thief; // so thrown coins go through the thief
  _thief->add_component<PhysicsComponent>(body);
  _thief->add_component<ThiefMovementComponent>(tile);

  // --- Loot: the first loot tile is the target, the level file says what the catch is ---
  auto loot_tiles = ls::find_tiles(ls::LOOT);
  if (loot_tiles.empty())
    throw std::string("Level has no loot tile ('l'): ") + _level_path;
  const LootInfo loot_info = Loot::read_info();
  _loot = Loot::create(*this, loot_tiles.front(), loot_info.size);
  _thief->add_component<CarryComponent>(_loot, loot_info);
  _thief->add_component<FootstepComponent>(); // only the thief has footsteps
  _thief->add_component<ThrowComponent>(this, Coins::read_start_count());

  // --- Guards: one per guard tile, route N goes to the Nth guard (reading order) ---
  auto spawns = ls::find_tiles(ls::ENEMY);
  auto routes = Guards::read_routes();
  if (routes.size() > spawns.size())
    std::cerr << _level_path << ": " << routes.size() << " routes but only "
              << spawns.size() << " guards; extra routes ignored\n";
  for (size_t i = 0; i < spawns.size(); ++i)
    _guards.push_back(Guards::create(*this, spawns[i],
                                     i < routes.size() ? routes[i] : Guards::Orders{}, _thief));

  // --- Doors: start closed. The thief uses E, guards open them as they walk through ---
  std::vector<std::weak_ptr<Entity>> guard_refs(_guards.begin(), _guards.end());
  for (const auto &cell : ls::find_tiles(ls::DOOR)) {
    auto door = make_entity();
    door->set_position(ls::get_tile_centre(cell));
    PhysicsComponent::Def body;
    body.type = b2_staticBody;
    body.shape = PhysicsComponent::Shape::Box;
    body.size = {tile, tile};
    door->add_component<PhysicsComponent>(body);
    door->add_component<DoorComponent>(cell, _thief, guard_refs);
    _doors.push_back(door);
  }

  // --- Security cameras, one per camera tile ---
  for (const auto &cell : ls::find_tiles(ls::CAMERA))
    _cameras.push_back(Cameras::create(*this, cell, _thief));

  // TODO: fuse boxes (to turn off lights and cameras).

  // --- HUD and overlay ---
  auto font = Resources::get<sf::Font>(param::font_path);
  _hud.setFont(*font);
  _hud.setCharacterSize(20);
  _hud.setStyle(sf::Text::Bold);
  _hud.setFillColor(sf::Color::White);
  _hud.setOutlineColor(sf::Color::Black);
  _hud.setOutlineThickness(1.f);
  _hud.setPosition(12.f, 8.f);
  _hud_extra.setFont(*font);
  _hud_extra.setCharacterSize(20);
  _hud_extra.setFillColor(sf::Color(200, 200, 210));
  _coin_icons.clear();
  _overlay_text.setFont(*font);
  _overlay_text.setCharacterSize(36);
  _overlay.setSize({static_cast<float>(param::game_width), static_cast<float>(param::game_height)});
  _overlay.setFillColor(sf::Color(0, 0, 0, 170));

  // Detection meter in the top right, filling orange to red. It shows whichever
  // guard is most alarmed.
  const sf::Vector2f meter_size(260.f, 16.f);
  const sf::Vector2f meter_pos(param::game_width - meter_size.x - 16.f, 12.f);
  _meter_back.setSize(meter_size);
  _meter_back.setPosition(meter_pos);
  _meter_back.setFillColor(sf::Color(40, 40, 50));
  _meter_back.setOutlineColor(sf::Color(120, 120, 130));
  _meter_back.setOutlineThickness(1.f);
  _meter_fill.setPosition(meter_pos);
  _meter_fill.setSize({0.f, meter_size.y});
  _meter_label.setFont(*font);
  _meter_label.setCharacterSize(16);
  _meter_label.setString("DETECTION");
  _meter_label.setPosition(meter_pos.x - 110.f, 9.f);
  _timer.setFont(*font);
  _timer.setCharacterSize(18);
  _timer.setFillColor(sf::Color(200, 200, 210));
  _timer.setPosition(meter_pos.x - 190.f, 8.f);

  _hint.setFont(*font);
  _hint.setCharacterSize(17);
  _hint.setFillColor(sf::Color(225, 225, 160));
  _hint_raw = hint; // laid out in refresh_texts(), once the prompts are filled in

  // Work out the next level, for "Enter - Next" on the escape screen.
  _next_level = -1;
  const size_t count = std::size(param::levels);
  for (size_t i = 0; i + 1 < count; ++i)
    if (_level_path == param::levels[i].path)
      _next_level = static_cast<int>(i + 1);

  Music::play(Music::for_current_level());
  _debug.load();
  set_status(Status::Playing);
}

void LevelScene::unload() {
  _thief.reset();
  _loot.reset();
  _guards.clear();
  _doors.clear();
  _cameras.clear();
  _end_sound.stop();
  Noise::clear();
  Scene::unload();
}

void LevelScene::set_status(Status s) {
  _status = s;
  GameSystem::set_physics_paused(s != Status::Playing);
  Music::set_ducked(s != Status::Playing);
  if (s == Status::Won) {
    _result = Score::rate(_run, _par);
    _old_best = Score::best(_level_path);
    _new_best = Score::record(_level_path, _run, _result);
  }
  if (s == Status::Caught || s == Status::Won) {
    const bool won = s == Status::Won;
    _end_sound.setBuffer(*Resources::get<sf::SoundBuffer>(won ? param::escaped_sound : param::caught_sound));
    _end_sound.setVolume((won ? param::escaped_volume : param::caught_volume) * param::sfx_volume / 100.f);
    _end_sound.play();
  }
  refresh_texts();
}

namespace {
// Swap {sneak}, {throw} and friends in a hint for whatever they're bound to.
std::string fill_prompts(std::string text) {
  const std::pair<const char *, Action> tokens[] = {
      {"{sneak}", Action::Sneak},       {"{sprint}", Action::Sprint}, {"{throw}", Action::Throw},
      {"{interact}", Action::Interact}, {"{drop}", Action::DropLoot}, {"{pause}", Action::Pause}};
  for (const auto &[token, action] : tokens)
    for (size_t at = text.find(token); at != std::string::npos; at = text.find(token))
      text.replace(at, std::char_traits<char>::length(token), Controls::prompt(action));
  return text;
}
}

void LevelScene::refresh_texts() {
  _texts_for_pad = Controls::using_gamepad();
  auto line = [](Action a, const std::string &what) { return "\n" + Controls::prompt(a) + " - " + what; };
  std::string overlay;
  if (_status == Status::Paused)
    overlay = "PAUSED\n" + line(Action::Pause, "Resume") + line(Action::Restart, "Restart") +
              line(Action::MainMenu, "Main menu");
  else if (_status == Status::Won) {
    // The score card, then what to do next.
    overlay = "ESCAPED!   Rating " + _result.rating + "\n";
    overlay += "\nTime       " + Score::time_text(_run.time) + "  (par " + Score::time_text(_par) + ")";
    overlay += "\nNoticed    " + std::to_string(_run.suspicions);
    overlay += "\nAlarms     " + std::to_string(_run.alarms);
    overlay += "\nScore      " + std::to_string(_result.points);
    if (_new_best)
      overlay += "  NEW BEST!";
    else
      overlay += "  (best " + std::to_string(_old_best.points) + ", " + _old_best.rating + ")";
    overlay += "\n";
    if (_next_level >= 0)
      overlay += line(Action::Confirm, std::string("Next: ") + param::levels[_next_level].name) +
                 line(Action::Restart, "Restart") + line(Action::MainMenu, "Main menu");
    else
      overlay += line(Action::Confirm, "Main menu") + line(Action::Restart, "Restart");
  }
  else if (_status == Status::Caught)
    overlay = "CAUGHT!\n" + line(Action::Restart, "Retry") + line(Action::Confirm, "Main menu");
  _overlay_text.setCharacterSize(_status == Status::Won ? 28 : 36); // the score card has more lines
  _overlay_text.setString(overlay);
  sf::FloatRect b = _overlay_text.getLocalBounds();
  _overlay_text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
  _overlay_text.setPosition(param::game_width / 2.f, param::game_height / 2.f);

  _hint.setString(fill_prompts(_hint_raw));
  _hint.setScale(1.f, 1.f);
  b = _hint.getLocalBounds();
  // If a hint is too long, shrink it to fit rather than cutting it off.
  const float fit = std::min(1.f, (param::game_width - 24.f) / std::max(b.width, 1.f));
  _hint.setScale(fit, fit);
  _hint.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
  _hint.setPosition(param::game_width / 2.f, param::game_height - param::hint_height / 2.f);
}

void LevelScene::update(const float &dt) {
  switch (_status) {
  case Status::Playing:
    if (Controls::pressed(Action::Pause)) {
      set_status(Status::Paused);
      return;
    }
    Scene::update(dt);
    Noise::process(_guards, dt); // guards hear this frame's noises, and the sound waves spread
    _run.time += dt;
    count_alerts();
    if (thief_caught())
      set_status(Status::Caught);
    else if (carrying_loot() && ls::get_tile_at(_thief->get_position()) == ls::END)
      set_status(Status::Won); // you only win by reaching the exit with the loot
    break;
  case Status::Paused:
    if (Controls::pressed(Action::Pause))
      set_status(Status::Playing);
    else if (Controls::pressed(Action::Restart))
      GameSystem::reload_active_scene();
    else if (Controls::pressed(Action::MainMenu))
      GameSystem::set_active_scene(Scenes::menu);
    break;
  case Status::Won:
    if (Controls::pressed(Action::Confirm) && _next_level >= 0)
      Scenes::start_level(param::levels[_next_level].path);
    else if (Controls::pressed(Action::Confirm) || Controls::pressed(Action::MainMenu))
      GameSystem::set_active_scene(Scenes::menu);
    else if (Controls::pressed(Action::Restart))
      GameSystem::reload_active_scene();
    break;
  case Status::Caught:
    if (Controls::pressed(Action::Confirm))
      GameSystem::set_active_scene(Scenes::menu);
    else if (Controls::pressed(Action::Restart))
      GameSystem::reload_active_scene();
    break;
  }

  std::vector<std::shared_ptr<Entity>> watchers(_guards);
  watchers.insert(watchers.end(), _cameras.begin(), _cameras.end());
  _debug.update(watchers);

  // Prompts follow whichever device you're using.
  if (Controls::using_gamepad() != _texts_for_pad)
    refresh_texts();

  // HUD line: the objective in bold, then the coins in hand as little coins,
  // then anything you can do right now.
  std::string objective;
  if (auto carry = _thief->get_component<CarryComponent>()) {
    const std::string &name = carry->get_info().name;
    if (carry->is_carrying())
      objective = "Escape with the " + name + "!  (" + Controls::prompt(Action::DropLoot) + ": drop)";
    else if (carry->can_pick_up())
      objective = Controls::prompt(Action::Interact) + ": take the " + name;
    else
      objective = "Steal the " + name;
  }
  _hud.setString(objective);
  float x = _hud.getPosition().x + _hud.getLocalBounds().width + param::hud_gap;
  const float mid_y = _hud.getPosition().y + _hud.getCharacterSize() * 0.6f;

  std::string extra;
  auto hand = _thief->get_component<ThrowComponent>();
  const int coins = hand ? hand->get_coins() : 0;
  const bool hands_full = hand && hand->hands_full();
  _coin_icons.resize(static_cast<size_t>(std::max(coins, 0)));
  for (auto &icon : _coin_icons) {
    icon.setRadius(param::hud_coin_radius);
    icon.setOrigin(param::hud_coin_radius, param::hud_coin_radius);
    // Greyed out while two-handed loot stops you throwing them.
    icon.setFillColor(hands_full ? sf::Color(110, 100, 70) : param::coin_colour);
    icon.setOutlineColor(sf::Color(120, 90, 20));
    icon.setOutlineThickness(1.5f);
    icon.setPosition(x + param::hud_coin_radius, mid_y);
    x += param::hud_coin_radius * 2.f + param::hud_coin_spacing;
  }
  if (hands_full && coins > 0)
    extra += "(hands full)";
  for (const auto &door : _doors) {
    auto d = door->get_component<DoorComponent>();
    if (d && d->thief_in_reach()) {
      extra += (extra.empty() ? "" : "    ") + Controls::prompt(Action::Interact) +
               (d->is_open() ? ": close door" : ": open door");
      break;
    }
  }
  _hud_extra.setString(extra);
  _hud_extra.setPosition(x + (coins > 0 ? param::hud_gap - param::hud_coin_spacing : 0.f), _hud.getPosition().y);

  float level = max_detection();
  _meter_fill.setSize({_meter_back.getSize().x * level, _meter_back.getSize().y});
  const sf::Color &lo = param::meter_low_colour, &hi = param::meter_high_colour;
  _timer.setString(Score::time_text(_run.time));
  _meter_fill.setFillColor(sf::Color(static_cast<sf::Uint8>(lo.r + (hi.r - lo.r) * level),
                                     static_cast<sf::Uint8>(lo.g + (hi.g - lo.g) * level),
                                     static_cast<sf::Uint8>(lo.b + (hi.b - lo.b) * level)));
}

bool LevelScene::carrying_loot() const {
  auto carry = _thief->get_component<CarryComponent>();
  return carry && carry->is_carrying();
}

float LevelScene::max_detection() const {
  float level = 0.f;
  for (const auto &guard : _guards)
    if (auto detection = guard->get_component<DetectionComponent>())
      level = std::max(level, detection->get_level());
  for (const auto &camera : _cameras)
    if (auto detection = camera->get_component<DetectionComponent>())
      level = std::max(level, detection->get_level());
  return level;
}

bool LevelScene::thief_caught() const {
  // Touching a guard that's chasing you loses the level.
  const float reach = param::catch_distance * ls::get_tile_size();
  for (const auto &guard : _guards) {
    auto brain = guard->get_component<StateMachineComponent>();
    if (!brain || brain->current_state() != "chase")
      continue;
    sf::Vector2f d = guard->get_position() - _thief->get_position();
    if (d.x * d.x + d.y * d.y <= reach * reach)
      return true;
  }
  return false;
}

void LevelScene::render() {
  ls::render(Renderer::get_window());
  Noise::render();
  Scene::render();
  _debug.render();
  Renderer::queue(&_hud, Renderer::Layer::UI);
  for (const auto &icon : _coin_icons)
    Renderer::queue(&icon, Renderer::Layer::UI);
  Renderer::queue(&_hud_extra, Renderer::Layer::UI);
  Renderer::queue(&_meter_label, Renderer::Layer::UI);
  Renderer::queue(&_timer, Renderer::Layer::UI);
  Renderer::queue(&_meter_back, Renderer::Layer::UI);
  Renderer::queue(&_meter_fill, Renderer::Layer::UI);
  if (!_hint.getString().isEmpty())
    Renderer::queue(&_hint, Renderer::Layer::UI);
  if (_status != Status::Playing) {
    Renderer::queue(&_overlay, Renderer::Layer::UI);
    Renderer::queue(&_overlay_text, Renderer::Layer::UI);
  }
}

void LevelScene::count_alerts() {
  auto note = [this](const Entity *who, const std::string &now) {
    std::string &before = _icons_seen[who];
    // A fresh "?" counts (not the "?" a guard shows while searching after a chase),
    // and so does every new "!".
    if (now == "?" && (before.empty() || before == "..."))
      ++_run.suspicions;
    else if (now == "!" && before != "!")
      ++_run.alarms;
    before = now;
  };
  for (const auto &guard : _guards)
    if (auto icon = guard->get_component<AlertIconComponent>())
      note(guard.get(), icon->shown());
  for (const auto &camera : _cameras)
    if (auto cam = camera->get_component<CameraComponent>())
      note(camera.get(), cam->shown());
}
