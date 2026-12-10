#include "door_cmp.hpp"
#include "controls.hpp"
#include "game_parameters.hpp"
#include "level_system.hpp"
#include "noise.hpp"
#include "physics_cmp.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include <algorithm>
#include <cmath>

using param = Parameters;
using ls = LevelSystem;

DoorComponent::DoorComponent(Entity *p, const sf::Vector2i &cell, std::weak_ptr<Entity> thief,
                             std::vector<std::weak_ptr<Entity>> guards)
    : Component(p), _cell(cell), _thief(std::move(thief)), _guards(std::move(guards)) {
  // Walls to the left and right mean the doorway goes across x, so the panel lies along x.
  _horizontal = ls::is_wall({cell.x - 1, cell.y}) || ls::is_wall({cell.x + 1, cell.y});

  const float tile = ls::get_tile_size();
  _panel.setSize({tile, param::door_thickness * tile});
  _panel.setOrigin(0.f, param::door_thickness * tile / 2.f); // the hinge end
  _panel.setFillColor(param::door_colour);
  _panel.setOutlineColor(sf::Color(60, 40, 20));
  _panel.setOutlineThickness(1.f);

  _sound.setBuffer(*Resources::get<sf::SoundBuffer>(param::door_sound));
  ls::set_door_closed(_cell, true);
}

float DoorComponent::distance_to(const Entity &e) const {
  sf::Vector2f d = e.get_position() - _parent->get_position();
  return std::sqrt(d.x * d.x + d.y * d.y) / ls::get_tile_size();
}

bool DoorComponent::thief_in_reach() const {
  auto thief = _thief.lock();
  return thief && distance_to(*thief) <= param::door_reach;
}

bool DoorComponent::doorway_occupied() const {
  // Circle against the door's square tile: find the closest point on the square.
  const float tile = ls::get_tile_size();
  const sf::Vector2f centre = _parent->get_position();
  auto overlaps = [&](const Entity &e, float radius_tiles) {
    sf::Vector2f p = e.get_position();
    sf::Vector2f closest(std::clamp(p.x, centre.x - tile / 2.f, centre.x + tile / 2.f),
                         std::clamp(p.y, centre.y - tile / 2.f, centre.y + tile / 2.f));
    sf::Vector2f d = p - closest;
    float r = radius_tiles * tile;
    return d.x * d.x + d.y * d.y < r * r;
  };
  if (auto thief = _thief.lock())
    if (overlaps(*thief, param::thief_radius))
      return true;
  for (const auto &g : _guards)
    if (auto guard = g.lock())
      if (overlaps(*guard, param::guard_body_radius))
        return true;
  return false;
}

void DoorComponent::set_open(bool open, bool by_thief, const Entity &opener) {
  if (open == _open)
    return;
  if (open) {
    // Swing away from whoever's opening it. A horizontal panel (0 = along +x, +90 =
    // pointing down) swings down when pushed from above. A vertical one (90 = down,
    // another +90 = pointing left) swings left when pushed from the right.
    const sf::Vector2f from = opener.get_position() - _parent->get_position();
    _swing_side = _horizontal ? (from.y < 0.f ? 1.f : -1.f) : (from.x > 0.f ? 1.f : -1.f);
  }
  if (by_thief) // guards don't react to doors other guards open
    Noise::emit(_parent->get_position(), param::door_noise, NoiseKind::Door);
  _open = open;
  ls::set_door_closed(_cell, !open);
  if (auto body = _parent->get_component<PhysicsComponent>()) {
    if (body->is_valid()) {
      if (open)
        b2Body_Disable(body->get_body());
      else
        b2Body_Enable(body->get_body());
    }
  }

  // Louder when the thief is close, so guards opening doors far away sound faint.
  float volume = param::door_volume * param::sfx_volume / 100.f;
  if (auto thief = _thief.lock()) {
    float falloff = 1.f - distance_to(*thief) / param::door_hear_range;
    volume *= std::clamp(falloff, param::door_min_volume, 1.f);
  }
  _sound.setVolume(volume);
  _sound.setPitch(open ? 1.f : 0.9f); // closing sounds a bit heavier
  _sound.play();
}

void DoorComponent::update(const float &dt) {
  // Thief: E opens or closes it (but never shuts it on someone in the doorway).
  if (thief_in_reach() && Controls::pressed(Action::Interact)) {
    if (auto thief = _thief.lock()) {
      if (!_open)
        set_open(true, true, *thief);
      else if (!doorway_occupied())
        set_open(false, true, *thief);
    }
  }

  // Guards open closed doors that are in their way.
  if (!_open) {
    for (const auto &g : _guards) {
      auto guard = g.lock();
      if (guard && distance_to(*guard) <= param::guard_door_reach) {
        set_open(true, false, *guard);
        break;
      }
    }
  }

  // Swing animation (eased, same at any frame rate).
  const float target = _open ? 1.f : 0.f;
  _swing += (target - _swing) * (1.f - std::exp(-param::door_swing_rate * dt));

  // The hinge is at one end of the doorway and the panel turns 90 degrees round it.
  const float tile = ls::get_tile_size();
  const sf::Vector2f centre = _parent->get_position();
  const sf::Vector2f hinge = _horizontal ? centre - sf::Vector2f(tile / 2.f, 0.f)
                                         : centre - sf::Vector2f(0.f, tile / 2.f);
  const float closed_angle = _horizontal ? 0.f : 90.f;
  _panel.setPosition(hinge);
  _panel.setRotation(closed_angle + 90.f * _swing * _swing_side);
}

void DoorComponent::render() { Renderer::queue(&_panel, Renderer::Layer::Objects); }
