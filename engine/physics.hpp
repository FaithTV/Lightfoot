#pragma once
#include <box2d/box2d.h>
#include <SFML/Graphics.hpp>

// A thin wrapper round the Box2D v3 world.
//
// The game is top-down, so physics and the screen use the same axes (+y is down
// in both). sv2_to_bv2 / bv2_to_sv2 only scale between pixels and metres,
// there's no flipping Y.
class Physics {
public:
    // Make the world. Top-down games want no gravity (the default).
    static void initialise(const b2Vec2& gravity = default_gravity);
    static void shutdown(); // destroys the world and every body in it
    static void update(const float&); // steps the simulation by one fixed step

    static bool is_initialised();
    static b2WorldId get_world_id();
    static void set_gravity(const b2Vec2& gravity);

    // Contacts that started or ended last step. Shapes need
    // enableContactEvents = true (PhysicsComponent sets it for you).
    static b2ContactEvents get_contact_events();
    // Sensor overlaps from last step. Both shapes need enableSensorEvents = true.
    static b2SensorEvents get_sensor_events();

    // Closest hit along a ray between two points on screen. Returns true if it hit
    // something and writes where (in screen space).
    static bool raycast(const sf::Vector2f& from, const sf::Vector2f& to,
                        sf::Vector2f& hit_point,
                        b2QueryFilter filter = b2DefaultQueryFilter());

    //Convert from b2Vec2 (metres) to a Vector2f (pixels)
    static const sf::Vector2f bv2_to_sv2(const b2Vec2& in);
    //Convert from Vector2f (pixels) to a b2Vec2 (metres)
    static const b2Vec2 sv2_to_bv2(const sf::Vector2f& in);
    // Flips Y for side-on games where physics +y is up. Lightfoot doesn't use it.
    static const sf::Vector2f invert_height(const sf::Vector2f& in,const int &game_height);

    //General parameters related to the physic engine
    static constexpr float physics_scale = 30.0f; //30 pixels = 1 meter
    static constexpr float physics_scale_inv = 1.0f / physics_scale;
    static constexpr int sub_step_count = 4; //specific box2d parameter (see box2d API)
    static constexpr float time_step = 1.0f / 60.0f; //fixed 60Hz physics step
    static constexpr b2Vec2 default_gravity = {0.0f, 0.0f}; // top-down, so no gravity
private:
    static b2WorldId _world_id;
};
