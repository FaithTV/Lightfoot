#include "loot.hpp"
#include "game_parameters.hpp"
#include "graphics_cmps.hpp"
#include "level_system.hpp"
#include <sstream>

using param = Parameters;
using ls = LevelSystem;

LootInfo Loot::read_info() {
  LootInfo info;
  for (const std::string &line : ls::get_metadata()) {
    const std::string prefix = "loot:";
    if (line.compare(0, prefix.size(), prefix) != 0)
      continue;
    std::istringstream words(line.substr(prefix.size()));
    std::string word, name;
    while (words >> word) {
      size_t eq = word.find('=');
      if (word == "two_handed") {
        info.two_handed = true;
      } else if (word == "heavy") {
        info.speed_multiplier = param::heavy_loot_speed;
      } else if (eq != std::string::npos) {
        std::string key = word.substr(0, eq), value = word.substr(eq + 1);
        float number;
        try {
          number = std::stof(value);
        } catch (...) {
          throw std::string("Bad loot value '") + word + "' in line: " + line;
        }
        if (key == "speed")
          info.speed_multiplier = number;
        else if (key == "noise")
          info.noise_multiplier = number;
        else if (key == "size")
          info.size = number;
        else
          throw std::string("Unknown loot setting '") + key + "' in line: " + line;
      } else {
        name += (name.empty() ? "" : " ") + word;
      }
    }
    if (!name.empty())
      info.name = name;
    break; // only one loot line per level
  }
  return info;
}

std::shared_ptr<Entity> Loot::create(Scene &scene, const sf::Vector2i &cell, float size_multiplier) {
  const float tile = ls::get_tile_size();
  auto loot = scene.make_entity();
  loot->set_position(ls::get_tile_centre(cell));
  auto shape = loot->add_component<ShapeComponent>();
  const float size = param::loot_size * size_multiplier * tile;
  shape->set_shape<sf::RectangleShape>(sf::Vector2f(size, size));
  shape->get_shape().setFillColor(param::loot_colour);
  shape->get_shape().setOutlineColor(sf::Color::White);
  shape->get_shape().setOutlineThickness(2.f);
  shape->set_layer(Renderer::Layer::Objects);
  return loot;
}
