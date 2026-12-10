#include "noise.hpp"
#include "game_parameters.hpp"
#include "hearing_cmp.hpp"
#include "level_system.hpp"
#include "renderer.hpp"
#include <algorithm>
#include <limits>
#include <queue>

using param = Parameters;
using ls = LevelSystem;

namespace {
struct PendingNoise {
  sf::Vector2f position;
  float radius;     // tiles
  float visibility; // wave brightness, 0..1
  NoiseKind kind;
  const Entity *source; // so it doesn't hear its own noise (can be null)
  sf::Vector2f report;  // where listeners are told the noise came from
};

// One sound wave being drawn: every tile it reached and how far that is from the source.
struct Wave {
  std::vector<std::pair<sf::Vector2i, float>> cells;
  float radius = 0.f; // tiles
  float visibility = 1.f;
  sf::Color colour;
  float age = 0.f;
  sf::VertexArray quads{sf::Quads};
};

// A noise on its way to a guard. It's handed over when the drawn wave gets
// there, so the guard reacts right as the player sees the sound arrive.
struct Delivery {
  std::weak_ptr<Entity> listener;
  sf::Vector2f where;
  float strength;
  NoiseKind kind;
  float delay; // seconds left
};

std::vector<PendingNoise> pending;
std::vector<Delivery> deliveries;
std::vector<Wave> waves; // render() queues pointers into this, so only change it in process()

float lifetime(const Wave &w) { return (w.radius + param::noise_wave_trail) / param::noise_wave_speed; }

// Rebuild the wave for how old it is now. Tiles the front has passed light up,
// brightest at the front and fading out over noise_wave_trail tiles behind it,
// and dimmer further from the source since it's quieter there.
void build(Wave &w) {
  w.quads.clear();
  const float front = w.age * param::noise_wave_speed;
  const float tile = ls::get_tile_size();
  const float inset = param::noise_wave_inset * tile;
  for (const auto &[cell, d] : w.cells) {
    if (d > front)
      continue; // not reached yet
    const float behind = front - d;
    const float glow = 1.f - behind / param::noise_wave_trail;
    if (glow <= 0.f)
      continue; // the front has already moved past
    const float falloff = 1.f - 0.45f * d / std::max(w.radius, 1e-3f);
    sf::Color c = w.colour;
    c.a = static_cast<sf::Uint8>(c.a * glow * falloff * w.visibility);
    const sf::Vector2f p = ls::get_tile_position(cell);
    w.quads.append({{p.x + inset, p.y + inset}, c});
    w.quads.append({{p.x + tile - inset, p.y + inset}, c});
    w.quads.append({{p.x + tile - inset, p.y + tile - inset}, c});
    w.quads.append({{p.x + inset, p.y + tile - inset}, c});
  }
}

// How far (in tiles) every reachable tile is from `source`, up to `radius`.
// Dijkstra over the walkable grid, walls and closed doors block it.
std::vector<float> spread(const sf::Vector2i &source, float radius) {
  const int w = ls::get_width(), h = ls::get_height();
  const float inf = std::numeric_limits<float>::infinity();
  std::vector<float> dist(w * h, inf);
  if (source.x < 0 || source.y < 0 || source.x >= w || source.y >= h || ls::is_wall(source))
    return dist;
  // The source tile can be solid itself (a door being slammed shut). The sound
  // still starts there and goes out both sides.

  using Item = std::pair<float, int>; // (distance, index)
  std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
  dist[source.y * w + source.x] = 0.f;
  open.push({0.f, source.y * w + source.x});
  static const sf::Vector2i dirs[8] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1},
                                       {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
  while (!open.empty()) {
    auto [d, i] = open.top();
    open.pop();
    if (d > dist[i])
      continue;
    const sf::Vector2i p(i % w, i / w);
    for (const auto &dir : dirs) {
      const sf::Vector2i n = p + dir;
      if (ls::is_solid(n))
        continue;
      const bool diagonal = dir.x != 0 && dir.y != 0;
      if (diagonal && (ls::is_solid({p.x + dir.x, p.y}) || ls::is_solid({p.x, p.y + dir.y})))
        continue; // sound can't squeeze diagonally between two walls
      const float nd = d + (diagonal ? 1.41421356f : 1.f);
      const int ni = n.y * w + n.x;
      if (nd <= radius && nd < dist[ni]) {
        dist[ni] = nd;
        open.push({nd, ni});
      }
    }
  }
  return dist;
}
}

void Noise::emit(const sf::Vector2f &position, float radius_tiles, NoiseKind kind, float visibility) {
  pending.push_back({position, radius_tiles, visibility, kind, nullptr, position});
}

void Noise::emit_alert(const Entity *guard, const sf::Vector2f &thief_seen_at, float radius_tiles) {
  pending.push_back({guard->get_position(), radius_tiles, 1.f, NoiseKind::Alert, guard, thief_seen_at});
}

void Noise::process(const std::vector<std::shared_ptr<Entity>> &listeners, float dt) {
  for (const auto &noise : pending) {
    const sf::Vector2i source = ls::get_tile_coord(noise.position);
    const std::vector<float> dist = spread(source, noise.radius);
    for (const auto &listener : listeners) {
      auto ears = listener->get_component<HearingComponent>();
      if (!ears || listener.get() == noise.source)
        continue;
      const sf::Vector2i cell = ls::get_tile_coord(listener->get_position());
      if (cell.x < 0 || cell.y < 0 || cell.x >= ls::get_width() || cell.y >= ls::get_height())
        continue;
      const float d = dist[cell.y * ls::get_width() + cell.x];
      if (d <= noise.radius)
        deliveries.push_back({listener, noise.report, 1.f - d / std::max(noise.radius, 1e-3f), noise.kind,
                              d / param::noise_wave_speed});
    }

    // The wave is drawn from exactly the same distances the guards heard.
    Wave wave;
    wave.radius = noise.radius;
    wave.visibility = noise.visibility;
    wave.colour = noise.kind == NoiseKind::Alert ? param::alert_wave_colour : param::noise_wave_colour;
    const int w = ls::get_width();
    for (int i = 0; i < static_cast<int>(dist.size()); ++i)
      if (dist[i] <= noise.radius)
        wave.cells.push_back({{i % w, i / w}, dist[i]});
    waves.push_back(std::move(wave));
  }
  pending.clear();

  // Hand over the noises whose wave has reached their guard.
  for (auto &delivery : deliveries) {
    delivery.delay -= dt;
    if (delivery.delay <= 0.f)
      if (auto listener = delivery.listener.lock())
        if (auto ears = listener->get_component<HearingComponent>())
          ears->hear(delivery.where, delivery.strength, delivery.kind);
  }
  deliveries.erase(std::remove_if(deliveries.begin(), deliveries.end(),
                                  [](const Delivery &d) { return d.delay <= 0.f; }),
                   deliveries.end());

  for (auto &wave : waves) {
    wave.age += dt;
    build(wave);
  }
  // Remove finished waves (fine to do here, render() only grabs pointers later).
  waves.erase(std::remove_if(waves.begin(), waves.end(), [](const Wave &w) { return w.age >= lifetime(w); }),
              waves.end());
}

void Noise::render() {
  for (const auto &wave : waves)
    Renderer::queue(&wave.quads, Renderer::Layer::Floor);
}

void Noise::clear() {
  pending.clear();
  deliveries.clear();
  waves.clear();
}
