#pragma once
#include "game_system.hpp"
#include <SFML/Audio.hpp>
#include <memory>

// Box2D collision categories. Walls and doors use the default category (1).
// Coins bounce off walls and doors but go straight through the thief (so you
// never hit yourself) and other coins (otherwise a coin lying on the floor knocks
// your next throw off course).
namespace CollisionBits {
  constexpr uint64_t world = 0x0001;
  constexpr uint64_t thief = 0x0002;
  constexpr uint64_t coin = 0x0004;
}

// A thrown coin. It slides across the floor slowing down (linear damping) and
// bounces off walls and closed doors, making a small noise each bounce. Once it
// drops below coin_land_speed it has landed, which makes the bigger noise (the
// actual distraction), and extra damping makes it settle. After that the thief
// can walk over it to pick it back up.
class CoinComponent : public Component {
public:
  CoinComponent(Entity *p, std::weak_ptr<Entity> thief);
  CoinComponent() = delete;

  void update(const float &dt) override;
  void render() override {}

  bool has_landed() const { return _landed; }

private:
  std::weak_ptr<Entity> _thief;
  bool _landed = false;
  sf::Vector2f _last_velocity;
  sf::Sound _sound;

  void clink(float noise_radius, float volume, float pitch);
};

namespace Coins {
  // How many coins to start with: the level's "coins: N" line, or start_coins.
  int read_start_count();

  // Spawns a coin at `from` moving at `velocity` (pixels per second).
  std::shared_ptr<Entity> throw_coin(Scene &scene, const sf::Vector2f &from,
                                     const sf::Vector2f &velocity, std::weak_ptr<Entity> thief);

  // The launch speed (pixels/s) that makes a coin land `distance` pixels away.
  float launch_speed(float distance);
}
