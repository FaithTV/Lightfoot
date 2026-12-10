#include "camera_cmp.hpp"
#include "alert_icon_cmp.hpp"
#include "detection_cmp.hpp"
#include "game_parameters.hpp"
#include "level_system.hpp"
#include "noise.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "vision_cmp.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

using param = Parameters;
using ls = LevelSystem;

namespace {
constexpr float two_pi = 6.28318531f;
float radians(float degrees) { return degrees * two_pi / 360.f; }
}

CameraComponent::CameraComponent(Entity *p, float base_angle) : Component(p), _base(base_angle) {
  const float tile = ls::get_tile_size();
  _body.setSize({0.5f * tile, 0.3f * tile});
  _body.setOrigin(0.15f * tile, 0.15f * tile); // pivot near the back, lens at the front
  _body.setFillColor(param::camera_colour);
  _body.setOutlineColor(sf::Color(20, 30, 60));
  _body.setOutlineThickness(1.f);
  _lens.setRadius(0.09f * tile);
  _lens.setOrigin(0.09f * tile, 0.09f * tile);

  _icon.setFont(*Resources::get<sf::Font>(param::font_path));
  _icon.setCharacterSize(static_cast<unsigned>(param::alert_icon_size * tile));
  _icon.setStyle(sf::Text::Bold);
  _icon.setOutlineColor(sf::Color::Black);
  _icon.setOutlineThickness(2.f);
  _parent->set_rotation(_base);
}

void CameraComponent::update(const float &dt) {
  auto detection = _parent->get_component<DetectionComponent>();
  const float half = radians(param::camera_sweep_degrees) / 2.f;

  // Point at the thief while they're in view, otherwise keep panning.
  float desired;
  if (detection && detection->sees_target()) {
    const sf::Vector2f d = detection->get_last_seen() - _parent->get_position();
    desired = std::atan2(d.y, d.x);
  } else {
    _sweep_time += dt;
    desired = _base + half * std::sin(two_pi * _sweep_time / param::camera_sweep_period);
  }
  // It's bolted to a wall, so it can only turn so far either way.
  const float limit = half + radians(param::camera_track_margin_degrees);
  float offset = std::clamp(std::remainder(desired - _base, two_pi), -limit, limit);
  desired = _base + offset;

  // Turn at a capped speed, so you can outrun it up close.
  const float diff = std::remainder(desired - _parent->get_rotation(), two_pi);
  const float cap = param::camera_turn_speed * dt;
  _parent->set_rotation(_parent->get_rotation() + std::clamp(diff, -cap, cap));

  // Alarm: switches on when the meter fills, off again once it's drained.
  if (detection) {
    if (detection->is_full())
      _alarmed = true;
    else if (detection->get_level() <= 0.f)
      _alarmed = false;
    _shout_timer -= dt;
    if (_alarmed && detection->sees_target() && _shout_timer <= 0.f) {
      _shout_timer = param::guard_alert_interval;
      Noise::emit_alert(_parent, detection->get_last_seen(), param::camera_alert_noise);
    }
    if (!_alarmed)
      _shout_timer = 0.f; // so the next alarm goes off straight away
  }

  // Update the drawing.
  const float degrees = _parent->get_rotation() * 360.f / two_pi;
  _body.setPosition(_parent->get_position());
  _body.setRotation(degrees);
  const float tile = ls::get_tile_size();
  const sf::Vector2f front(std::cos(_parent->get_rotation()), std::sin(_parent->get_rotation()));
  _lens.setPosition(_parent->get_position() + front * (0.32f * tile));
  _lens.setFillColor(_alarmed ? param::guard_alert_colour : sf::Color(200, 230, 255));

  const std::string icon = _alarmed ? "!" : (detection && detection->get_level() > 0.f ? "?" : "");
  if (icon != _icon.getString()) {
    AlertIcons::play_pop(_sound, _parent, _icon.getString().toAnsiString(), icon);
    _icon.setString(icon);
    _icon.setFillColor(_alarmed ? param::guard_alert_colour : param::guard_patrol_colour);
    const sf::FloatRect b = _icon.getLocalBounds();
    _icon.setOrigin(b.left + b.width / 2.f, b.top + b.height);
  }
  _icon.setPosition(_parent->get_position() + sf::Vector2f(0.f, -0.4f * tile));
}

void CameraComponent::render() {
  Renderer::queue(&_body, Renderer::Layer::Objects);
  Renderer::queue(&_lens, Renderer::Layer::Objects);
  if (!_icon.getString().isEmpty())
    Renderer::queue(&_icon, Renderer::Layer::Overhead);
}

std::shared_ptr<Entity> Cameras::create(Scene &scene, const sf::Vector2i &cell, const std::shared_ptr<Entity> &thief) {
  const float tile = ls::get_tile_size();
  // Face away from the walls round the tile (add up the open directions).
  sf::Vector2f away(0.f, 0.f);
  static const sf::Vector2i dirs[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto &d : dirs)
    if (ls::is_wall(cell + d))
      away -= sf::Vector2f(d);
  if (away.x == 0.f && away.y == 0.f) {
    std::cerr << "Camera at (" << cell.x << ", " << cell.y << ") has no wall next to it; facing right\n";
    away = {1.f, 0.f};
  }
  const float base = std::atan2(away.y, away.x);

  auto camera = scene.make_entity();
  // Push it back against its wall a little, off the tile centre.
  const float len = std::sqrt(away.x * away.x + away.y * away.y);
  camera->set_position(ls::get_tile_centre(cell) - away / len * (0.25f * tile));

  // Brain first, then the senses (read next frame), same as the guards.
  camera->add_component<CameraComponent>(base);
  camera->add_component<VisionComponent>(param::camera_vision_range * tile, radians(param::camera_fov_degrees),
                                         param::vision_rays);
  camera->add_component<DetectionComponent>(thief, param::camera_detect_multiplier, false);
  return camera;
}
