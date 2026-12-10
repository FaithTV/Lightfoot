#include "debug_overlay.hpp"
#include "controls.hpp"
#include "detection_cmp.hpp"
#include "game_parameters.hpp"
#include "hearing_cmp.hpp"
#include "level_system.hpp"
#include "pathfinding_cmp.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "state_machine.hpp"
#include <cmath>

using param = Parameters;
using ls = LevelSystem;

namespace {
const sf::Color path_colour{80, 255, 160, 220};
const sf::Color seen_colour{255, 80, 80, 230};

void line(sf::VertexArray &lines, const sf::Vector2f &a, const sf::Vector2f &b, const sf::Color &c) {
  lines.append({a, c});
  lines.append({b, c});
}
}

void DebugOverlay::load() {
  _banner.setFont(*Resources::get<sf::Font>(param::font_path));
  _banner.setCharacterSize(param::debug_text_size);
  _banner.setFillColor(sf::Color::White);
  _banner.setOutlineColor(sf::Color::Black);
  _banner.setOutlineThickness(1.f);
  _banner.setPosition(12.f, param::hud_height + 4.f);
  _labels.clear();
  _lines.clear();
}

void DebugOverlay::update(const std::vector<std::shared_ptr<Entity>> &guards) {
  if (Controls::pressed(Action::DebugOverlay))
    Debug::overlay = !Debug::overlay;
  if (Debug::overlay && Controls::pressed(Action::DebugFastDetect))
    Debug::fast_detect = !Debug::fast_detect;

  _lines.clear();
  if (!Debug::overlay)
    return;

  _banner.setString(std::string("DEBUG (F1)   F2 fast detection: ") + (Debug::fast_detect ? "ON" : "off"));

  const float tile = ls::get_tile_size();
  auto font = Resources::get<sf::Font>(param::font_path);
  _labels.resize(guards.size());
  for (size_t i = 0; i < guards.size(); ++i) {
    const auto &guard = guards[i];
    const sf::Vector2f pos = guard->get_position();

    // The rest of its path.
    if (auto legs = guard->get_component<PathfindingComponent>()) {
      sf::Vector2f from = pos;
      for (const auto &point : legs->remaining_points()) {
        line(_lines, from, point, path_colour);
        from = point;
      }
    }

    std::string text = "camera"; // nothing with a brain, so it's a camera
    if (auto brain = guard->get_component<StateMachineComponent>())
      text = brain->current_state();

    // Where it last saw the thief, while it's alert.
    auto detection = guard->get_component<DetectionComponent>();
    if (detection) {
      text += "  " + std::to_string(static_cast<int>(std::round(detection->get_level() * 100.f))) + "%";
      if (detection->get_level() > 0.f || text.rfind("chase", 0) == 0) {
        const sf::Vector2f p = detection->get_last_seen();
        const float r = 0.2f * tile;
        line(_lines, p + sf::Vector2f(-r, -r), p + sf::Vector2f(r, r), seen_colour);
        line(_lines, p + sf::Vector2f(-r, r), p + sf::Vector2f(r, -r), seen_colour);
      }
    }

    // How fed up it is with distractions.
    if (auto ears = guard->get_component<HearingComponent>()) {
      const int coins = ears->get_fatigue(NoiseKind::Coin);
      if (coins > 0)
        text += "\ncoins " + std::to_string(coins) + "/" +
                std::to_string(HearingComponent::fatigue_limit(NoiseKind::Coin)) +
                (ears->is_fatigued(NoiseKind::Coin) ? " IGNORING" : "");
    }

    sf::Text &label = _labels[i];
    label.setFont(*font);
    label.setCharacterSize(param::debug_text_size);
    label.setFillColor(sf::Color::White);
    label.setOutlineColor(sf::Color::Black);
    label.setOutlineThickness(1.f);
    label.setString(text);
    const sf::FloatRect b = label.getLocalBounds();
    label.setOrigin(b.left + b.width / 2.f, b.top);
    label.setPosition(pos + sf::Vector2f(0.f, 0.5f * tile));
  }
}

void DebugOverlay::render() {
  if (!Debug::overlay)
    return;
  Renderer::queue(&_lines, Renderer::Layer::Debug);
  for (const auto &label : _labels)
    Renderer::queue(&label, Renderer::Layer::Debug);
  Renderer::queue(&_banner, Renderer::Layer::Debug);
}
