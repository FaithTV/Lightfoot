#pragma once
#include "ecm.hpp"
#include "renderer.hpp"
#include <SFML/Graphics.hpp>


// Draws an sf::Shape where the entity is, turned the same way. Characters layer by default.
class ShapeComponent : public Component {
public:
  ShapeComponent() = delete;
  explicit ShapeComponent(Entity *const p);

  // Follows the entity's position and rotation (radians -> degrees).
  void update(const float &dt) override;
  void render() override;

  sf::Shape &get_shape() const;

  // Makes the shape and centres its origin, so it's drawn centred on the entity
  // and turns round its middle.
  template <typename T, typename... Targs>
  void set_shape(Targs... params) {
    _shape = std::make_shared<T>(params...);
    centre_origin();
  }
  // Call this again if you resize the shape (setRadius, setSize, setPoint...).
  void centre_origin();

  void set_layer(Renderer::Layer layer) { _layer = layer; }
  Renderer::Layer get_layer() const { return _layer; }
protected:
  std::shared_ptr<sf::Shape> _shape;
  Renderer::Layer _layer = Renderer::Layer::Characters;
};


// Draws a textured sf::Sprite where the entity is, turned the same way. Characters layer by default.
class SpriteComponent : public Component {
protected:
  std::shared_ptr<sf::Sprite> _sprite;
  std::shared_ptr<sf::Texture> _texture;
  Renderer::Layer _layer = Renderer::Layer::Characters;
public:
  SpriteComponent() = delete;

  explicit SpriteComponent(Entity* p);
  // Follows the entity's position and rotation (radians -> degrees).
  void update(const float &dt) override;
  void render() override;

  sf::Sprite& get_sprite() const;

  // Sets the texture (the whole image) and centres the origin, so the sprite is
  // drawn centred on the entity and turns round its middle.
  void set_texture(std::shared_ptr<sf::Texture> tex);
  // Use part of the texture (one frame of a sprite sheet, say). Re-centres it.
  void set_texture_rect(const sf::IntRect &rect);
  // Call this again if you change the sprite's texture rect yourself.
  void centre_origin();

  void set_layer(Renderer::Layer layer) { _layer = layer; }
  Renderer::Layer get_layer() const { return _layer; }
};
