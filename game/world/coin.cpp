#include "coin.hpp"
#include "game_parameters.hpp"
#include "graphics_cmps.hpp"
#include "level_system.hpp"
#include "noise.hpp"
#include "physics_cmp.hpp"
#include "resources.hpp"
#include "throw_cmp.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

using param = Parameters;
using ls = LevelSystem;

namespace {
float length(const sf::Vector2f &v) { return std::sqrt(v.x * v.x + v.y * v.y); }
}

CoinComponent::CoinComponent(Entity *p, std::weak_ptr<Entity> thief)
    : Component(p), _thief(std::move(thief)) {
  _sound.setBuffer(*Resources::get<sf::SoundBuffer>(param::coin_clink_sound));
  if (auto body = _parent->get_component<PhysicsComponent>())
    _last_velocity = body->get_velocity();
}

void CoinComponent::clink(float noise_radius, float volume, float pitch) {
  Noise::emit(_parent->get_position(), noise_radius, NoiseKind::Coin); // this is what the guards hear
  // And this is what the player hears, quieter the further away the coin is.
  float v = volume * param::sfx_volume / 100.f;
  if (auto thief = _thief.lock()) {
    float d = length(thief->get_position() - _parent->get_position()) / ls::get_tile_size();
    v *= std::clamp(1.f - d / param::coin_hear_range, param::coin_min_volume, 1.f);
  }
  _sound.setVolume(v);
  _sound.setPitch(pitch);
  _sound.play();
}

void CoinComponent::update(const float &) {
  auto body = _parent->get_component<PhysicsComponent>();
  if (!body || !body->is_valid())
    return;
  const float tile = ls::get_tile_size();
  const sf::Vector2f velocity = body->get_velocity();

  if (!_landed) {
    // A bounce is a sudden change of direction (damping on its own never turns it).
    const float before = length(_last_velocity), now = length(velocity);
    if (before > param::coin_land_speed * tile && now > 1e-3f) {
      const float cos_turn = (_last_velocity.x * velocity.x + _last_velocity.y * velocity.y) / (before * now);
      if (cos_turn < std::cos(param::coin_bounce_angle * 3.14159265f / 180.f))
        clink(param::coin_bounce_noise, param::coin_clink_volume * 0.7f, 1.15f);
    }
    if (now < param::coin_land_speed * tile) {
      _landed = true;
      b2Body_SetLinearDamping(body->get_body(), param::coin_slide_damping);
      clink(param::coin_land_noise, param::coin_clink_volume, 1.f);
    }
  } else if (auto thief = _thief.lock()) {
    // Walk over a landed coin to pick it back up.
    if (length(thief->get_position() - _parent->get_position()) <= param::coin_pickup_reach * tile) {
      if (auto hand = thief->get_component<ThrowComponent>()) {
        hand->add_coin();
        _parent->set_for_delete();
      }
    }
  }
  _last_velocity = velocity;
}

int Coins::read_start_count() {
  for (const std::string &line : ls::get_metadata()) {
    const std::string prefix = "coins:";
    if (line.compare(0, prefix.size(), prefix) != 0)
      continue;
    std::istringstream in(line.substr(prefix.size()));
    int n = 0;
    if (!(in >> n) || n < 0)
      throw std::string("Bad coin count in line: ") + line;
    return n;
  }
  return param::start_coins;
}

float Coins::launch_speed(float distance) {
  // Box2D applies damping each step as v *= 1 / (1 + h*c). Adding up that series,
  // a coin thrown at v0 goes v0 * (1 + h*c) / c before stopping. It counts as
  // landed at coin_land_speed, so solve for the v0 that lands it `distance` away.
  const float c = param::coin_damping, h = param::time_step;
  const float land = param::coin_land_speed * ls::get_tile_size();
  return distance * c / (1.f + h * c) + land;
}

std::shared_ptr<Entity> Coins::throw_coin(Scene &scene, const sf::Vector2f &from,
                                          const sf::Vector2f &velocity, std::weak_ptr<Entity> thief) {
  const float r = param::coin_radius * ls::get_tile_size();
  auto coin = scene.make_entity();
  coin->set_position(from);

  auto shape = coin->add_component<ShapeComponent>();
  shape->set_shape<sf::CircleShape>(r);
  shape->get_shape().setFillColor(param::coin_colour);
  shape->get_shape().setOutlineColor(sf::Color(150, 110, 20));
  shape->get_shape().setOutlineThickness(1.f);
  shape->set_layer(Renderer::Layer::Objects);

  PhysicsComponent::Def body;
  body.type = b2_dynamicBody;
  body.shape = PhysicsComponent::Shape::Circle;
  body.size = {2.f * r, 2.f * r};
  body.restitution = param::coin_restitution;
  body.linear_damping = param::coin_damping;
  body.bullet = true; // it's small and fast, so stop it tunnelling through thin walls and doors
  body.category = CollisionBits::coin;
  body.mask = ~(CollisionBits::thief | CollisionBits::coin); // so coins already on the floor never knock a throw off course
  auto physics = coin->add_component<PhysicsComponent>(body);
  physics->set_velocity(velocity);

  coin->add_component<CoinComponent>(std::move(thief));
  return coin;
}
