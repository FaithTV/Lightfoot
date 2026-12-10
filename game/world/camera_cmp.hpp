#pragma once
#include "game_system.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <memory>

// A security camera. It sits on a 'c' tile, faces away from the wall next to it
// and pans back and forth over camera_sweep_degrees. Its components, in update
// order:
//   CameraComponent     the brain: pan, follow the thief, raise the alarm
//   VisionComponent     the same cone the guards use
//   DetectionComponent  the same meter the guards use
//
// When it can see the thief it stops panning and follows them, but it can only
// turn so far past the ends of its pan (camera_track_margin). Once its meter
// fills it raises the alarm, which works like a guard's shout but carries
// further (camera_alert_noise), and repeats every guard_alert_interval while it
// can still see you. Guards who hear it run over. Cameras can't catch you.
class CameraComponent : public Component {
public:
  // base_angle is the middle of the pan, in radians.
  CameraComponent(Entity *p, float base_angle);
  CameraComponent() = delete;

  void update(const float &dt) override;
  void render() override;

  bool is_alarmed() const { return _alarmed; }
  std::string shown() const { return _icon.getString(); } // "", "?" or "!"

private:
  float _base;
  float _sweep_time = 0.f;
  float _shout_timer = 0.f;
  bool _alarmed = false;
  sf::RectangleShape _body;
  sf::CircleShape _lens;
  sf::Text _icon;
  sf::Sound _sound;
};

namespace Cameras {
  // A camera on `cell`, watching for `thief`. It faces away from the walls round
  // the tile, so one in a corner looks diagonally out of the corner.
  std::shared_ptr<Entity> create(Scene &scene, const sf::Vector2i &cell, const std::shared_ptr<Entity> &thief);
}
