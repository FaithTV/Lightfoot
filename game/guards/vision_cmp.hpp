#pragma once
#include "ecm.hpp"
#include <SFML/Graphics.hpp>

// A guard's sight: a cone in front of it that walls cut off. The cone gets
// rebuilt from raycasts every frame, and it's exactly the shape the guard sees
// with, so what you see on screen is what the guard sees. Drawn on the Floor layer.
class VisionComponent : public Component {
public:
  // range in pixels, fov is the full cone angle in radians, rays is how smooth the cone is.
  VisionComponent(Entity *p, float range, float fov, int rays);
  VisionComponent() = delete;

  void update(const float &dt) override;
  void render() override;

  // In range, inside the cone and not behind a wall.
  bool can_see(const sf::Vector2f &point) const;

  float get_range() const { return _range; }
  void set_colour(const sf::Color &c) { _colour = c; }

private:
  float _range;
  float _fov;
  int _rays;
  sf::Color _colour = sf::Color(255, 255, 255, 50);
  sf::VertexArray _cone{sf::TriangleFan};
};
