# Troubleshooting

## The dock is missing

Confirm the plugin binary and data directory were installed for the same OBS architecture, then restart OBS and check **Docks**.

## Graphics do not appear

- Confirm the current scene is a regular OBS scene.
- Confirm the OBS Browser plugin is installed.
- Move `Newsroom Control | Graphics` to the top of the Sources list.
- Check that the graphic status reads `LIVE-GRAFIK AKTIV`.

## Playback is blank

- Confirm VLC source support is installed.
- Test the clip directly in VLC.
- Prefer common H.264/AAC MP4 files while diagnosing.
- Verify the selected path still exists.

When filing an issue, attach an OBS log and exact reproduction steps. Never include stream keys or account credentials.
