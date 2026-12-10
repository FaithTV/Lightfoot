#pragma once
#include "ecm.hpp"
#include <box2d/box2d.h>

// Gives the entity a Box2D body. Every update the entity's position (and
// rotation, unless it's fixed) is copied from the body, so move it through this
// component (set_velocity / impulse / teleport), not set_position.
//
// The body is destroyed along with the component, so deleting entities or
// unloading scenes doesn't leak bodies. Sizes and positions are all in pixels,
// the conversion happens inside.
class PhysicsComponent : public Component {
public:
  enum class Shape { Circle, Box };

  struct Def {
    b2BodyType type = b2_dynamicBody;
    Shape shape = Shape::Circle;
    sf::Vector2f size = {20.f, 20.f}; // for a circle size.x is the diameter, for a box it's width/height
    float density = 1.f;
    float friction = 0.f;
    float restitution = 0.f;   // bounciness, 0..1
    float linear_damping = 0.f; // above 0 makes things slide to a stop (like floor friction, top-down)
    bool fixed_rotation = true;
    bool is_sensor = false;     // only reports overlaps, doesn't actually collide
    bool bullet = false;        // continuous collision, for fast things like coins
    // Collision filtering: two shapes only collide if each one's mask includes
    // the other's category. By default everything is category 1 and hits everything,
    // which is also what the walls use.
    uint64_t category = 0x0001;
    uint64_t mask = ~0ull;
  };

  PhysicsComponent(Entity *p, const Def &def);
  PhysicsComponent() = delete;
  ~PhysicsComponent() override;

  void update(const float &dt) override;
  void render() override {}

  b2BodyId get_body() const { return _body; }
  b2ShapeId get_shape() const { return _shape; }
  bool is_valid() const;

  // Velocity in pixels per second.
  void set_velocity(const sf::Vector2f &v);
  sf::Vector2f get_velocity() const;
  // Impulse in pixel units (mass * px/s).
  void impulse(const sf::Vector2f &i);
  // Move it instantly, like when spawning.
  void teleport(const sf::Vector2f &pos);

protected:
  b2BodyId _body = b2_nullBodyId;
  b2ShapeId _shape = b2_nullShapeId;
  bool _fixed_rotation = true;
};
