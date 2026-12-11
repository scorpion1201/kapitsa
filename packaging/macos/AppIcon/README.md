# Kapitsa's app icon (LUXTUDIO)

A caricature of the owner of luxtud.io on the blog's lavender, made for the macOS app icon guidelines (Human Interface
Guidelines, "App icons", revised 28 October 2026):

- **Square and unmasked, full bleed.** 1024 x 1024 px, sRGB, opaque; the background reaches every edge and nothing is
  cut to a rounded rectangle or a circle. macOS applies the rounded-rectangle mask itself.
- **Centred.** The face sits in the middle of the canvas; the shoulders run off the bottom edge, so no strip of empty
  background is left below them.
- **Filled shapes, crisp edges, no effects.** No outlines, gradients, glows, highlights or shadows: Liquid Glass adds
  its own.

| File | What it is |
| --- | --- |
| `AppIcon-1024.png` | The whole icon, one layer: the HIG's nonlayered format, and the source of every web copy |
| `layers/1-foreground.png` | The figure alone on transparency, the foreground layer for Icon Composer |

## A Liquid Glass icon in Icon Composer

1. Xcode > Open Developer Tool > Icon Composer, then save the file as `AppIcon`.
2. Drag `layers/1-foreground.png` into the sidebar.
3. Select the icon, then in the Style inspector set Fill to Solid, `#a89aee` (luxtud.io's `--primary`).
4. Check Default, Dark and Mono for iOS / macOS, and save. Icon Composer derives the dark, clear and tinted versions.

## Where the icon is used

The chat page (`src/server/chat.html`) embeds three copies as data URLs, because its Content-Security-Policy loads
images from `data:` only:

- the tab icon, 64 px, with the rounded-rectangle silhouette (a browser tab draws no mask);
- the `apple-touch-icon`, 180 px and square, which Safari's Add to Dock masks itself (the Dock app is named Kapitsa);
- `--avatar`, 224 px, drawn round in the bar and in the empty conversation.

The engine view (`src/server/engine.html`) embeds the tab icon too. After changing the icon, rebuild those copies from
`AppIcon-1024.png` and rebuild `kapitsa`: the pages are compiled into the binary.
