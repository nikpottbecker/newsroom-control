# Developer Guide

The project follows the official `obsproject/obs-plugintemplate` build system.

## Stack

- C++17
- libobs and obs-frontend-api
- Qt 6 Widgets
- Bundled local HTML graphics renderer
- GitHub Actions release builds

## Local checks

1. Validate `buildspec.json` and `CMakePresets.json`.
2. Configure with the platform CMake preset.
3. Build `RelWithDebInfo`.
4. Install into an isolated OBS test environment.
5. Test dock loading, source creation, playback, graphics, transitions, shutdown, and scene-collection switching.

Contributions should remain safe for live production and avoid external network dependencies by default.
