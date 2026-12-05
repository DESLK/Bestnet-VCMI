# Bestnet Graphics — experimental integration

This branch ports the 0.2 Hermite experiment into the SDL3 client. It is not a release. The upstream GPL license remains in effect.

Enable by merging into the existing user settings video object (do not overwrite the entire file):

```json
{"driver":"opengl","bestnetHermite":true,"upscalingFilter":"none","downscalingFilter":"linear","targetfps":120,"vsync":true}
```

Compare with metal or automatic (empty driver). Restart after changes. Hermite is opt-in and only active on GPU upscaling; otherwise the original rendering path is used. It is a separable smoothstep approximation, not a confirmed match to the Heroes III HD Mod filter.

## Visual Match acceptance targets
- Match the reference's richer grass, red and gold UI and dark background without crushing shadows or clipping highlights.
- Optional vivid asset grading is implemented at GPU texture creation, with a gamut-limited 1.35 saturation factor and a slight midtone lift. This is not a full-frame shader: software draws, premultiplied-alpha assets, and other upload paths remain unchanged. A final GPU postprocess and independent controls are still outstanding.
- Verify identical scene, map, hero, output and logical resolution for A/B. The supplied reference and baseline differ in layout and hero, so they cannot establish an exact color transform.
- Test both Metal and OpenGL, resize, cursor, adventure map, town, battle, screenshots, frametime, memory, and 60/120 FPS targets. Actual performance unknown.
- Full SDL3 compilation and Mac visual verification outstanding. Built-in screenshots still use upstream capture, not the Hermite output.

Follow docs/developers/Building_macOS.md and docs/developers/Conan.md, macos-arm profile and -DENABLE_SDL3=ON. No game assets included.

## Experimental color comparison

Set video.bestnetColorProfile to "vivid" or "classic" (default). Restart for consistent A/B comparison because already composited layers may retain older colors. The original asset and palette are not changed; texture cache identity includes the requested profile. The input references are 2048x1152 sRGB PNGs, with approximate HSV saturation 84% versus 62% in a grass-area sample. Different hero, map objects, scaling, and layout prevent exact pixel matching. Vivid is a starting point, not measured visual equivalence.

## HeroesGL (Verok) Hermite port

Source: https://github.com/dblblaster/HeroesGL/blob/d47b8a7ca2795809aba0fbf39357ad44c3dceffe/src/glsl/hermite/fragment.glsl (MIT, Copyright 2020 Oleksiy Ryabchun). The original shader is preserved for reference in third_party/heroesgl/hermite.glsl. BestnetHermiteMath.h ports its quintic coordinate remapping into the existing SDL3 separable GPU pass; it is not the Windows DirectDraw wrapper or a direct GLSL runtime. Intermediate texture quantization can differ from the original single pass. Verok's optional color levels are not enabled or ported here; use classic for faithful neutral comparison. Actual HD Mod settings and output remain unverified.
