#define _USE_MATH_DEFINES
#include "graphics_cmps.hpp"
#include "renderer.hpp"
#include <cmath>

void ShapeComponent::update(const float &dt) {
  _shape->setPosition(_parent->get_position());
  _shape->setRotation(static_cast<float>(_parent->get_rotation() / M_PI * 180.0));
}

void ShapeComponent::centre_origin() {
  sf::FloatRect b = _shape->getLocalBounds();
  _shape->setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
}

void ShapeComponent::render() { Renderer::queue(_shape.get(), _layer); }

sf::Shape& ShapeComponent::get_shape() const { return *_shape; }

ShapeComponent::ShapeComponent(Entity* p) : Component(p), _shape(std::make_shared<sf::CircleShape>()) {}


void SpriteComponent::set_texture(std::shared_ptr<sf::Texture> tex)
{
  _texture = tex;
  // resetRect = true, so it uses the whole new texture even if it's a different size.
  _sprite->setTexture(*_texture, true);
  centre_origin();
}

void SpriteComponent::set_texture_rect(const sf::IntRect &rect) {
  _sprite->setTextureRect(rect);
  centre_origin();
}

void SpriteComponent::centre_origin() {
  sf::FloatRect b = _sprite->getLocalBounds();
  _sprite->setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
}
sf::Sprite& SpriteComponent::get_sprite() const { return *_sprite; }


SpriteComponent::SpriteComponent(Entity* p)
    : Component(p), _sprite(std::make_shared<sf::Sprite>()) {}

void SpriteComponent::update(const float &dt) {
  _sprite->setPosition(_parent->get_position());
  _sprite->setRotation(static_cast<float>(_parent->get_rotation() / M_PI * 180.0));
}

void SpriteComponent::render() { Renderer::queue(_sprite.get(), _layer); }
