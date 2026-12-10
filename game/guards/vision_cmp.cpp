#define _USE_MATH_DEFINES
#include "vision_cmp.hpp"
#include "renderer.hpp"
#include "sight.hpp"
#include <cmath>

VisionComponent::VisionComponent(Entity *p, float range, float fov, int rays)
    : Component(p), _range(range), _fov(fov), _rays(rays < 2 ? 2 : rays) {}

void VisionComponent::update(const float &) {
  const sf::Vector2f origin = _parent->get_position();
  const float facing = _parent->get_rotation();
  _cone.clear();
  _cone.append(sf::Vertex(origin, _colour));
  // The cone fades out towards its edge, so further away reads as harder to see.
  sf::Color edge = _colour;
  edge.a = static_cast<sf::Uint8>(_colour.a / 3);
  for (int i = 0; i <= _rays; ++i) {
    float angle = facing - _fov / 2.f + _fov * static_cast<float>(i) / _rays;
    sf::Vector2f end = origin + sf::Vector2f(std::cos(angle), std::sin(angle)) * _range;
    _cone.append(sf::Vertex(Sight::cast(origin, end), edge));
  }
}

void VisionComponent::render() { Renderer::queue(&_cone, Renderer::Layer::Floor); }

bool VisionComponent::can_see(const sf::Vector2f &point) const {
  const sf::Vector2f origin = _parent->get_position();
  const sf::Vector2f d = point - origin;
  const float dist_sq = d.x * d.x + d.y * d.y;
  if (dist_sq > _range * _range)
    return false;
  // Angle between where it's facing and the point, wrapped to [-pi, pi].
  float diff = std::atan2(d.y, d.x) - _parent->get_rotation();
  diff = std::remainder(diff, 2.f * static_cast<float>(M_PI));
  if (std::abs(diff) > _fov / 2.f)
    return false;
  return Sight::clear(origin, point);
}
