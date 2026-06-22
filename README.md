# Newsroom Control for OBS Studio

[Website](https://nikpottbecker.github.io/newsroom-control/) · [Quickstart](wiki/Quickstart.md) · [Documentation](wiki/Home.md) · [Report a bug](https://github.com/nikpottbecker/newsroom-control/issues)

Newsroom Control is a native OBS dock for small newsrooms and live-news channels. It puts clip playback, lower thirds, tickers, breaking-news graphics and matching transitions into one operator-friendly panel.

> **Beta source preview:** the project is ready for public testing, but has not yet shipped a signed binary release.

## Features

- Native **Playback**, **Graphics**, and **Transitions** tabs inside OBS
- VLC-based clip cue and take workflow
- Lower third, breaking-news banner, ticker, and source attribution
- Automatic browser-source insertion into the current program scene
- Bundled blue signature and red breaking-news stingers
- Native transition selector for Signature, Breaking, and standard Fade
- No Node.js process or external web service required

## Requirements

The first beta targets Windows x64 and OBS Studio 31 or newer. It requires the OBS Browser and VLC sources included with standard OBS installations. Media feeds and redistribution rights are not bundled; operators must supply their own licensed inputs.

## Get started

1. Read the [Quickstart](wiki/Quickstart.md).
2. Add your licensed media URLs or local clips in the Playback tab.
3. Create the graphics browser source from the Graphics tab.
4. Select a bundled stinger or standard fade from Transitions.

The [Graphics guide](wiki/Graphics-Guide.md), [Playback guide](wiki/Playback-Guide.md), and [Troubleshooting guide](wiki/Troubleshooting.md) cover the complete workflow.

## Building

This repository follows the official `obsproject/obs-plugintemplate` workflow. GitHub Actions builds the plugin; a semantic-version tag such as `0.1.0-beta1` creates a draft release and Windows installer artifact.

## Contributing and security

Contributions are welcome—see [CONTRIBUTING.md](CONTRIBUTING.md). Please report security issues according to [SECURITY.md](SECURITY.md), not in a public issue.

## License

GPL-2.0-or-later. See [LICENSE](LICENSE).
