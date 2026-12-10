#include "alert_icon_cmp.hpp"
#include "detection_cmp.hpp"
#include "game_parameters.hpp"
#include <algorithm>
#include "hearing_cmp.hpp"
#include "level_system.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "state_machine.hpp"
#include <cmath>

using param = Parameters;
using ls = LevelSystem;

AlertIconComponent::AlertIconComponent(Entity *p) : Component(p) {
  _text.setFont(*Resources::get<sf::Font>(param::font_path));
  _text.setCharacterSize(static_cast<unsigned>(param::alert_icon_size * ls::get_tile_size()));
  _text.setStyle(sf::Text::Bold);
  _text.setOutlineColor(sf::Color::Black);
  _text.setOutlineThickness(2.f);
}

namespace {
// How loud a sound from `source` should be: full volume next to the thief,
// fading to guard_sound_min_volume by guard_sound_hear_range tiles away.
float volume_near_thief(Entity *source, float volume) {
  float v = volume * param::sfx_volume / 100.f;
  if (auto detection = source->get_component<DetectionComponent>())
    if (auto thief = detection->get_target()) {
      const sf::Vector2f d = thief->get_position() - source->get_position();
      const float tiles = std::sqrt(d.x * d.x + d.y * d.y) / ls::get_tile_size();
      v *= std::clamp(1.f - tiles / param::guard_sound_hear_range, param::guard_sound_min_volume, 1.f);
    }
  return v;
}
}

void AlertIcons::play_pop(sf::Sound &sound, Entity *source, const std::string &from, const std::string &to) {
  // Only things getting worse make a sound: "?" showing up, or "!" showing up.
  if (to == "!" && from != "!") {
    sound.setBuffer(*Resources::get<sf::SoundBuffer>(param::guard_alert_sound));
    sound.setVolume(volume_near_thief(source, param::guard_alert_volume));
    sound.play();
  } else if (to == "?" && from.empty()) {
    sound.setBuffer(*Resources::get<sf::SoundBuffer>(param::guard_suspicious_sound));
    sound.setVolume(volume_near_thief(source, param::guard_suspicious_volume));
    sound.play();
  }
}

void AlertIconComponent::update(const float &dt) {
  _time += dt;
  std::string want;
  if (auto brain = _parent->get_component<StateMachineComponent>()) {
    const std::string &state = brain->current_state();
    if (state == "suspicious" || state == "investigate" || state == "search")
      want = "?";
    else if (state == "chase")
      want = "!";
  }
  // A guard ignoring a noise it's fed up with shrugs.
  if (want.empty())
    if (auto ears = _parent->get_component<HearingComponent>())
      if (ears->is_shrugging())
        want = "...";

  if (want != _shown) {
    AlertIcons::play_pop(_sound, _parent, _shown, want);
    _shown = want;
    _pop_timer = param::alert_pop_time;
    _text.setString(_shown);
    _text.setFillColor(_shown == "!"     ? param::guard_alert_colour
                       : _shown == "?" ? param::guard_patrol_colour
                                       : param::shrug_colour);
    sf::FloatRect b = _text.getLocalBounds();
    _text.setOrigin(b.left + b.width / 2.f, b.top + b.height); // bottom centre
  }
  if (_shown.empty())
    return;

  // Pop: start big and shrink back to normal.
  _pop_timer = std::max(0.f, _pop_timer - dt);
  float scale = 1.f + param::alert_pop_scale * (_pop_timer / param::alert_pop_time);
  _text.setScale(scale, scale);

  // Float above the guard, bobbing a little.
  const float tile = ls::get_tile_size();
  float bob = std::sin(_time * 6.f) * 0.06f * tile;
  _text.setPosition(_parent->get_position() + sf::Vector2f(0.f, -0.55f * tile + bob));
}

void AlertIconComponent::render() {
  if (!_shown.empty())
    Renderer::queue(&_text, Renderer::Layer::Overhead);
}
