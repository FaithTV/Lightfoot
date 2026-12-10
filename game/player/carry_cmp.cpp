#include "carry_cmp.hpp"
#include "controls.hpp"
#include "game_parameters.hpp"
#include "graphics_cmps.hpp"
#include "level_system.hpp"
#include "resources.hpp"
#include "thief_cmp.hpp"

using param = Parameters;
using ls = LevelSystem;

CarryComponent::CarryComponent(Entity *p, std::weak_ptr<Entity> loot, const LootInfo &info)
    : Component(p), _loot(std::move(loot)), _info(info) {
  _pickup_sound.setBuffer(*Resources::get<sf::SoundBuffer>(param::loot_pickup_sound));
  _pickup_sound.setVolume(param::loot_pickup_volume * param::sfx_volume / 100.f);
}

bool CarryComponent::can_pick_up() const {
  auto loot = _loot.lock();
  if (_carrying || !loot)
    return false;
  const float reach = param::pickup_reach * ls::get_tile_size();
  sf::Vector2f d = loot->get_position() - _parent->get_position();
  return d.x * d.x + d.y * d.y <= reach * reach;
}

void CarryComponent::pick_up() {
  auto loot = _loot.lock();
  if (!loot)
    return;
  _carrying = true;
  _pickup_sound.play();
  if (auto move = _parent->get_component<ThiefMovementComponent>())
    move->set_speed_multiplier(_info.speed_multiplier);
  if (auto shape = loot->get_component<ShapeComponent>())
    shape->set_layer(Renderer::Layer::Overhead); // while carried it's drawn over the thief
}

void CarryComponent::drop() {
  auto loot = _loot.lock();
  _carrying = false;
  if (auto move = _parent->get_component<ThiefMovementComponent>())
    move->set_speed_multiplier(1.f);
  if (!loot)
    return;
  loot->set_position(_parent->get_position());
  if (auto shape = loot->get_component<ShapeComponent>())
    shape->set_layer(Renderer::Layer::Objects);
}

void CarryComponent::update(const float &) {
  if (!_carrying && can_pick_up() && Controls::pressed(Action::Interact))
    pick_up();
  else if (_carrying && Controls::pressed(Action::DropLoot))
    drop();

  if (_carrying)
    if (auto loot = _loot.lock())
      loot->set_position(_parent->get_position());
}
