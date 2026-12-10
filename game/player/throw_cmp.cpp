#include "throw_cmp.hpp"
#include "carry_cmp.hpp"
#include "coin.hpp"
#include "controls.hpp"
#include "game_parameters.hpp"
#include "level_system.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "sight.hpp"
#include <algorithm>
#include <cmath>

using param = Parameters;
using ls = LevelSystem;

namespace {
float length(const sf::Vector2f &v) { return std::sqrt(v.x * v.x + v.y * v.y); }
}

ThrowComponent::ThrowComponent(Entity *p, Scene *scene, int coins)
    : Component(p), _scene(scene), _coins(coins) {
  _toss.setBuffer(*Resources::get<sf::SoundBuffer>(param::coin_toss_sound));
  _pickup.setBuffer(*Resources::get<sf::SoundBuffer>(param::coin_clink_sound));
  const float tile = ls::get_tile_size();
  _marker.setRadius(param::coin_radius * tile * 2.5f);
  _marker.setOrigin(_marker.getRadius(), _marker.getRadius());
  _marker.setFillColor(sf::Color::Transparent);
  _marker.setOutlineThickness(2.f);
}

bool ThrowComponent::hands_full() const {
  auto carry = _parent->get_component<CarryComponent>();
  return carry && carry->is_carrying() && carry->get_info().two_handed;
}

bool ThrowComponent::can_throw() const { return _coins > 0 && !hands_full(); }

void ThrowComponent::add_coin() {
  ++_coins;
  _pickup.setVolume(param::coin_pickup_volume * param::sfx_volume / 100.f);
  _pickup.setPitch(1.3f); // small and close, so brighter than a landing
  _pickup.play();
}

void ThrowComponent::update(const float &) {
  if (Controls::pressed(Action::Throw) && can_throw())
    _aiming = true;
  if (!_aiming)
    return;
  if (!can_throw()) { // say you picked up two-handed loot while aiming
    _aiming = false;
    return;
  }
  update_preview();
  if (Controls::released(Action::Throw)) {
    throw_coin();
    _aiming = false;
  }
}

void ThrowComponent::update_preview() {
  const float tile = ls::get_tile_size();
  const sf::Vector2f from = _parent->get_position();
  sf::Vector2f dir = Controls::aim_position(from, param::coin_throw_range * tile) - from;
  float dist = length(dir);
  dir = dist > 1e-3f ? dir / dist : sf::Vector2f(1.f, 0.f);
  dist = std::clamp(dist, param::coin_min_throw * tile, param::coin_throw_range * tile);
  _target = from + dir * dist;

  // Where a wall cuts the throw short (the coin will bounce off it).
  const sf::Vector2f hit = Sight::cast(from, _target);
  const bool blocked = length(hit - _target) > 1.f;
  const sf::Vector2f end = hit;
  const float shown = length(end - from);

  // Dotted arc: a lob seen from slightly above, so it bulges up the screen.
  const int count = std::max(2, static_cast<int>(shown / (param::aim_dot_spacing * tile)));
  _dots.resize(count);
  const float lift = param::aim_arc_height * dist;
  for (int i = 0; i < count; ++i) {
    const float t = (i + 1) / static_cast<float>(count + 1);
    const float arc_t = t * shown / dist; // the arc is for the whole throw
    sf::Vector2f p = from + (end - from) * t;
    p.y -= 4.f * lift * arc_t * (1.f - arc_t);
    auto &dot = _dots[i];
    dot.setRadius(0.05f * tile);
    dot.setOrigin(dot.getRadius(), dot.getRadius());
    dot.setPosition(p);
    dot.setFillColor(param::aim_colour);
  }
  _marker.setPosition(end);
  _marker.setOutlineColor(blocked ? param::aim_blocked_colour : param::aim_colour);
}

void ThrowComponent::throw_coin() {
  const sf::Vector2f from = _parent->get_position();
  sf::Vector2f d = _target - from;
  const float dist = length(d);
  if (dist < 1e-3f)
    return;
  const sf::Vector2f velocity = d / dist * Coins::launch_speed(dist);
  // The coin keeps a weak pointer to the thief (for picking it up and for volume).
  std::weak_ptr<Entity> self;
  for (const auto &e : _scene->get_entities())
    if (e.get() == _parent)
      self = e;
  Coins::throw_coin(*_scene, from, velocity, self);
  --_coins;
  _toss.setVolume(param::coin_toss_volume * param::sfx_volume / 100.f);
  _toss.play();
}

void ThrowComponent::render() {
  if (!_aiming)
    return;
  for (const auto &dot : _dots)
    Renderer::queue(&dot, Renderer::Layer::Overhead);
  Renderer::queue(&_marker, Renderer::Layer::Overhead);
}
