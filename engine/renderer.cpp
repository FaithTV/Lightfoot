#include "renderer.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

static std::array<std::vector<const sf::Drawable *>, static_cast<size_t>(Renderer::Layer::Count)> layers;
static sf::RenderWindow *rw = nullptr;
static sf::View view;
static sf::Vector2f logical;
static sf::Text sharp_text; // reused scratch copy for drawing text sharply

void Renderer::initialise(sf::RenderWindow &r, const sf::Vector2f &logical_size) {
  rw = &r;
  logical = logical_size;
  view = sf::View(sf::FloatRect(0.f, 0.f, logical.x, logical.y));
  on_resize(r.getSize().x, r.getSize().y);
}

sf::RenderWindow &Renderer::get_window() {
  if (rw == nullptr)
    throw std::runtime_error("No render window set!");
  return *rw;
}

const sf::View &Renderer::get_view() { return view; }

sf::Vector2f Renderer::get_logical_size() { return logical; }

void Renderer::on_resize(unsigned int width, unsigned int height) {
  if (width == 0 || height == 0 || logical.x <= 0.f || logical.y <= 0.f)
    return;
  // Biggest viewport with the right aspect ratio, centred (black bars top/bottom or sides).
  float window_ratio = static_cast<float>(width) / static_cast<float>(height);
  float game_ratio = logical.x / logical.y;
  sf::FloatRect viewport(0.f, 0.f, 1.f, 1.f);
  if (window_ratio > game_ratio) {
    viewport.width = game_ratio / window_ratio;
    viewport.left = (1.f - viewport.width) / 2.f;
  } else {
    viewport.height = window_ratio / game_ratio;
    viewport.top = (1.f - viewport.height) / 2.f;
  }
  view.setViewport(viewport);
  if (rw)
    rw->setView(view);
}

void Renderer::shutdown() {
  for (auto &layer : layers)
    layer.clear();
  rw = nullptr;
}

void Renderer::update(const float &) {}

void Renderer::render() {
  if (rw == nullptr) {
    throw std::runtime_error("No render window set!");
  }
  rw->setView(view);
  // How many real pixels one logical pixel covers. Text drawn at its own size and
  // then stretched by the view goes blurry, so at any other scale it's redrawn
  // with the glyphs rasterised at the real size and shrunk back by the same
  // amount: same place and size on screen, sharp at every resolution.
  const float scale = view.getViewport().width * static_cast<float>(rw->getSize().x) / logical.x;
  const bool sharpen = std::abs(scale - 1.f) > 0.01f;
  for (auto &layer : layers) {
    for (const sf::Drawable *d : layer) {
      const auto *text = sharpen ? dynamic_cast<const sf::Text *>(d) : nullptr;
      if (text == nullptr) {
        rw->draw(*d);
        continue;
      }
      sharp_text = *text;
      const unsigned size = std::max(1u, static_cast<unsigned>(std::lround(text->getCharacterSize() * scale)));
      const float k = static_cast<float>(size) / static_cast<float>(text->getCharacterSize());
      sharp_text.setCharacterSize(size);
      sharp_text.setOutlineThickness(text->getOutlineThickness() * k);
      sharp_text.setOrigin(text->getOrigin() * k);
      sharp_text.setScale(text->getScale() / k);
      rw->draw(sharp_text);
    }
    layer.clear();
  }
}

void Renderer::queue(const sf::Drawable *s, Layer layer) {
  if (s != nullptr && layer < Layer::Count)
    layers[static_cast<size_t>(layer)].push_back(s);
}
