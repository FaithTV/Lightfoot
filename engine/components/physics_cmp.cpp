#include "physics_cmp.hpp"
#include "physics.hpp"
#include <stdexcept>

PhysicsComponent::PhysicsComponent(Entity *p, const Def &def)
    : Component(p), _fixed_rotation(def.fixed_rotation) {
  if (!Physics::is_initialised())
    throw std::runtime_error("PhysicsComponent needs physics: pass physics_enabled = true to GameSystem::start");

  b2BodyDef body_def = b2DefaultBodyDef();
  body_def.type = def.type;
  body_def.position = b2ToPos(Physics::sv2_to_bv2(p->get_position()));
  body_def.rotation = b2MakeRot(p->get_rotation());
  body_def.linearDamping = def.linear_damping;
  body_def.fixedRotation = def.fixed_rotation;
  body_def.isBullet = def.bullet;
  body_def.userData = p; // so contact and sensor events can find the entity
  _body = b2CreateBody(Physics::get_world_id(), &body_def);

  b2ShapeDef shape_def = b2DefaultShapeDef();
  shape_def.density = def.density;
  shape_def.material.friction = def.friction;
  shape_def.material.restitution = def.restitution;
  shape_def.isSensor = def.is_sensor;
  shape_def.enableSensorEvents = true;
  shape_def.enableContactEvents = true;
  shape_def.userData = p;
  shape_def.filter.categoryBits = def.category;
  shape_def.filter.maskBits = def.mask;

  const sf::Vector2f half = def.size * 0.5f * Physics::physics_scale_inv;
  if (def.shape == Shape::Circle) {
    b2Circle circle{{0.f, 0.f}, half.x};
    _shape = b2CreateCircleShape(_body, &shape_def, &circle);
  } else {
    b2Polygon box = b2MakeBox(half.x, half.y);
    _shape = b2CreatePolygonShape(_body, &shape_def, &box);
  }
}

PhysicsComponent::~PhysicsComponent() {
  // The world might already be gone (it gets remade on every scene change).
  if (is_valid())
    b2DestroyBody(_body);
}

bool PhysicsComponent::is_valid() const {
  return Physics::is_initialised() && b2Body_IsValid(_body);
}

void PhysicsComponent::update(const float &) {
  if (!is_valid())
    return;
  _parent->set_position(Physics::bv2_to_sv2(b2ToVec2(b2Body_GetPosition(_body))));
  if (!_fixed_rotation)
    _parent->set_rotation(b2Rot_GetAngle(b2Body_GetRotation(_body)));
}

void PhysicsComponent::set_velocity(const sf::Vector2f &v) {
  if (is_valid())
    b2Body_SetLinearVelocity(_body, Physics::sv2_to_bv2(v));
}

sf::Vector2f PhysicsComponent::get_velocity() const {
  if (!is_valid())
    return {0.f, 0.f};
  return Physics::bv2_to_sv2(b2Body_GetLinearVelocity(_body));
}

void PhysicsComponent::impulse(const sf::Vector2f &i) {
  if (is_valid())
    b2Body_ApplyLinearImpulseToCenter(_body, Physics::sv2_to_bv2(i), true);
}

void PhysicsComponent::teleport(const sf::Vector2f &pos) {
  _parent->set_position(pos);
  if (is_valid())
    b2Body_SetTransform(_body, b2ToPos(Physics::sv2_to_bv2(pos)), b2Body_GetRotation(_body));
}
