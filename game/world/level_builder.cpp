#include "level_builder.hpp"
#include "level_system.hpp"
#include "physics.hpp"

using ls = LevelSystem;

void LevelBuilder::create_wall_colliders() {
  const float tile = ls::get_tile_size();
  for (int y = 0; y < ls::get_height(); ++y) {
    int x = 0;
    while (x < ls::get_width()) {
      if (ls::get_tile({x, y}) != ls::WALL) {
        ++x;
        continue;
      }
      int run_start = x;
      while (x < ls::get_width() && ls::get_tile({x, y}) == ls::WALL)
        ++x;
      const int run_length = x - run_start;

      // Middle of the run, in pixels.
      sf::Vector2f top_left = ls::get_tile_position({run_start, y});
      sf::Vector2f size(run_length * tile, tile);
      sf::Vector2f centre = top_left + size * 0.5f;

      b2BodyDef body_def = b2DefaultBodyDef();
      body_def.type = b2_staticBody;
      body_def.position = b2ToPos(Physics::sv2_to_bv2(centre));
      b2BodyId body = b2CreateBody(Physics::get_world_id(), &body_def);

      b2ShapeDef shape_def = b2DefaultShapeDef();
      b2Vec2 half = Physics::sv2_to_bv2(size * 0.5f);
      b2Polygon box = b2MakeBox(half.x, half.y);
      b2CreatePolygonShape(body, &shape_def, &box);
    }
  }
}
