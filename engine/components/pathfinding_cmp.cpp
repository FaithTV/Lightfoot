#include "pathfinding_cmp.hpp"
#include <algorithm>
#include <cmath>

PathfindingComponent::PathfindingComponent(Entity* p, float tile_size, float speed,
                                           sf::Vector2f offset)
    : Component(p), _tile_size(tile_size), _speed(speed), _offset(offset) {}

void PathfindingComponent::set_path(const std::vector<sf::Vector2i>& path) {
  _index = 0;
  _path = path;
}

std::vector<sf::Vector2f> PathfindingComponent::remaining_points() const {
  std::vector<sf::Vector2f> points;
  for (size_t i = _index; i < _path.size(); ++i)
    points.push_back(_offset + sf::Vector2f(_path[i]) * _tile_size);
  return points;
}

void PathfindingComponent::face(float angle, float dt) {
  if (_turn_smoothing <= 0.f) {
    _parent->set_rotation(angle);
    return;
  }
  // Go the short way round, eased (the same at any frame rate).
  const float two_pi = 6.28318531f;
  float diff = std::remainder(angle - _parent->get_rotation(), two_pi);
  float step = diff * (1.f - std::exp(-_turn_smoothing * dt));
  if (_max_turn_speed > 0.f) {
    float cap = _max_turn_speed * dt;
    step = std::clamp(step, -cap, cap);
  }
  _parent->set_rotation(_parent->get_rotation() + step);
}

void PathfindingComponent::update(const float &dt) {
  float budget = _speed * dt; // how far we can go this frame
  bool turned = false;
  while (budget > 0.f && _index < _path.size()) {
    sf::Vector2f target = _offset + sf::Vector2f(_path[_index]) * _tile_size;
    sf::Vector2f delta = target - _parent->get_position();
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    // Turn once a frame, towards the cell we're heading for.
    if (!turned && dist > 1e-4f) {
      face(std::atan2(delta.y, delta.x), dt);
      turned = true;
    }
    if (dist <= budget) {
      _parent->set_position(target);
      budget -= dist;
      ++_index;
    } else {
      _parent->set_position(_parent->get_position() + delta / dist * budget);
      budget = 0.f;
    }
  }
}
