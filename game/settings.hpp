#pragma once

// Player settings saved between runs: the graphics options and the control
// bindings. They live in settings.cfg in %APPDATA%/Lightfoot, as plain "name=value"
// lines, so they're easy to read or delete by hand. Anything missing or broken
// in the file just keeps its default.
namespace Settings {
  // Read settings.cfg (if there is one) and apply it. Call before GameSystem::start.
  void load();
  // Write the current graphics options and bindings to settings.cfg.
  void save();
}
