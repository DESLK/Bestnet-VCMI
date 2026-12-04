# Bestnet Graphics — experimental integration

This branch ports the 0.2 Hermite experiment into the SDL3 client. It is not a release. The upstream GPL license remains in effect.

Enable by merging into the existing user settings video object (do not overwrite the entire file):

```json
{"driver":"opengl","bestnetHermite":true,"upscalingFilter":"none","downscalingFilter":"linear","targetfps":120,"vsync":true}
```

Compare with metal or automatic (empty driver). Restart after changes. Hermite is opt-in and only active on GPU upscaling; otherwise the original rendering path is used. It is a separable smoothstep approximation, not a confirmed match to the Heroes III HD Mod filter.

## Visual Match acceptance targets
- Match the reference's richer grass, red and gold UI and dark background without crushing shadows or clipping highlights.
- Implement optional saturation, gamma and contrast via a backend-compatible GPU postprocess; do not read back the frame each refresh. Not implemented in this commit.
- Verify identical scene, map, hero, output and logical resolution for A/B. The supplied reference and baseline differ in layout and hero, so they cannot establish an exact color transform.
- Test both Metal and OpenGL, resize, cursor, adventure map, town, battle, screenshots, frametime, memory, and 60/120 FPS targets. Actual performance unknown.
- Full SDL3 compilation and Mac visual verification outstanding. Built-in screenshots still use upstream capture, not the Hermite output.

Follow docs/developers/Building_macOS.md and docs/developers/Conan.md, macos-arm profile and -DENABLE_SDL3=ON. No game assets included.
