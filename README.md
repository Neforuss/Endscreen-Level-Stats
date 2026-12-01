# Endscreen Level Stats

Geode mod for Geometry Dash. Adds the blue **i** level-stats button to the Level Complete screen (under the Death Tracker skull when installed).

| | |
|---|---|
| GD | 2.2081 (Geode 5.11.2), 2.2091 (Geode 6.1.0) |
| Platforms | Windows, Android; macOS/iOS build via CI |

## Download
[`dist/`](dist) (or Releases): pick the `.geode` matching your GD version → `<GD folder>/geode/mods/`.

## Popup
Total attempts, total jumps, clicks / time of best attempt, normal %, practice %, progresses. Same labels and colours as the level page.

## Settings
| Setting | Default |
|---|---|
| Open stats automatically | off |
| Auto-open delay (s) | 1.5 |
| Button X / Y offset | 0 / 0 |

Pairs with [Completion Clipper](https://github.com/Neforuss/completion-clipper): opening the popup extends the clip.

## Build
```
geode build
```

## License
MIT
