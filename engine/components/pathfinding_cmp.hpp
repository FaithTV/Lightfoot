#pragma once
#include "ecm.hpp"
#include <vector>

// Moves the entity smoothly along a path of grid cells (from a_star::path_find,
// say). Cell (x, y) is at offset + (x, y) * tile_size, which with
// offset = LevelSystem::get_offset() is the tile's top-left corner, so add half a
// tile (or use LevelSystem::get_tile_centre(0,0)) to walk through the middles.
// As it moves the entity turns to face where it's going, instantly by default,
// or eased with set_turn_smoothing so corners are a quick swing instead of a snap.
class PathfindingComponent : public Component {
protected:
  std::vector<sf::Vector2i> _path;
  size_t _index = 0;
  float _tile_size;
  float _speed;          // pixels per second
  sf::Vector2f _offset;
  float _turn_smoothing = 0.f; // 0 = snap, otherwise how fast it eases round (per second)
  float _max_turn_speed = 0.f; // max radians per second while easing, 0 = no limit

  void face(float angle, float dt);

public:
  explicit PathfindingComponent(Entity* p, float tile_size, float speed = 100.f,
                                sf::Vector2f offset = sf::Vector2f(0.f, 0.f));
  PathfindingComponent() = delete;

  void update(const float &) override;
  void render() override {}

  void set_path(const std::vector<sf::Vector2i>& path);
  void set_speed(float speed) { _speed = speed; }
  // Ease round towards the way it's walking. Higher rate = snappier.
  // max_turn_speed caps it in rad/s (0 = no cap). A rate of 0 goes back to snapping.
  void set_turn_smoothing(float rate, float max_turn_speed = 0.f) {
    _turn_smoothing = rate;
    _max_turn_speed = max_turn_speed;
  }
  bool is_finished() const { return _index >= _path.size(); }
  // Where the cells it still has to walk to are, in order (for the debug overlay).
  std::vector<sf::Vector2f> remaining_points() const;
};
