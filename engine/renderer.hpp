#pragma once
#include <SFML/Graphics.hpp>

// Draw queue with layers. Anything queued during a frame gets drawn at the end
// of it, in game coordinates, one layer at a time (lowest first) and in the
// order it was queued within a layer.
//
// Level tiles (LevelSystem::render) are drawn straight to the window before the
// queue, so they're always under everything.
//
// queue() only keeps a raw pointer, so whatever you queue has to still exist at
// the end of the frame. Never queue a local variable or a temporary.
namespace Renderer {
    enum class Layer {
        Floor,      // painted on the floor: vision cones, sound waves
        Objects,    // loot, coins, doors, fuse boxes, cameras
        Characters, // thief and guards (the default)
        Overhead,   // above the characters: "?" / "!" icons, the aim arc
        Debug,      // debug overlay (paths, labels), over the world but under the HUD
        UI,         // HUD, menus, pause and win screens
        Count
    };

    // logical_size is the game's fixed resolution (1280x720). The window can be
    // any size, the game gets scaled to fit with black bars.
    void initialise(sf::RenderWindow &, const sf::Vector2f &logical_size);
    sf::RenderWindow &get_window();
    const sf::View &get_view();
    sf::Vector2f get_logical_size();
    // Work out the black bars again after the window is resized.
    void on_resize(unsigned int width, unsigned int height);

    void shutdown();
    void update(const float &);
    void queue(const sf::Drawable *s, Layer layer = Layer::Characters);
    void render();
};
