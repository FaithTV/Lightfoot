#include "physics.hpp"

b2WorldId Physics::_world_id = b2_nullWorldId;

void Physics::initialise(const b2Vec2& gravity){
    if (is_initialised())
        shutdown();
    b2WorldDef world_def = b2DefaultWorldDef();
    world_def.gravity = gravity;
    _world_id = b2CreateWorld(&world_def);
}

void Physics::shutdown(){
    if (is_initialised())
        b2DestroyWorld(_world_id);
    _world_id = b2_nullWorldId;
}

void Physics::update(const float &time_step){
    if (is_initialised())
        b2World_Step(_world_id,time_step,sub_step_count);
}

bool Physics::is_initialised(){
    return b2World_IsValid(_world_id);
}

b2WorldId Physics::get_world_id(){
  return _world_id;
}

void Physics::set_gravity(const b2Vec2& gravity){
    if (is_initialised())
        b2World_SetGravity(_world_id, gravity);
}

b2ContactEvents Physics::get_contact_events(){
  return b2World_GetContactEvents(_world_id);
}

b2SensorEvents Physics::get_sensor_events(){
  return b2World_GetSensorEvents(_world_id);
}

bool Physics::raycast(const sf::Vector2f& from, const sf::Vector2f& to,
                      sf::Vector2f& hit_point, b2QueryFilter filter){
  if (!is_initialised())
    return false;
  b2Vec2 origin = sv2_to_bv2(from);
  b2Vec2 translation = b2Sub(sv2_to_bv2(to), origin);
  b2RayResult result = b2World_CastRayClosest(_world_id, b2ToPos(origin), translation, filter);
  if (!result.hit)
    return false;
  hit_point = bv2_to_sv2(b2ToVec2(result.point));
  return true;
}

//Convert from b2Vec2 to a Vector2f
const sf::Vector2f Physics::bv2_to_sv2(const b2Vec2& in) {
  return sf::Vector2f(in.x * physics_scale, (in.y * physics_scale));
}
//Convert from Vector2f to a b2Vec2
const b2Vec2 Physics::sv2_to_bv2(const sf::Vector2f& in) {
  return {in.x * physics_scale_inv, in.y * physics_scale_inv};
}
//Convert from screenspace.y to physics.y (as they are the other way around)
const sf::Vector2f Physics::invert_height(const sf::Vector2f& in, const int& game_height) {
  return sf::Vector2f(in.x, game_height - in.y);
}
