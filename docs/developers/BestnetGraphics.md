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

Source: https://github.com/dblblaster/HeroesGL/blob/d47b8a7ca2795809aba0fbf39357ad44c3dceffe/src/glsl/hermite/fragment.glsl (MIT, Copyright 2020 Oleksiy Ryabchun). The original shader is preserved for reference in third_party/heroesgl/hermite.glsl. BestnetHermiteMath.h ports its quintic coordinate remapping into the existing SDL3 separable GPU pass; it is not the Windows DirectDraw wrapper or a direct GLSL runtime. Intermediate texture quantization can differ from the original single pass. Verok saturation and gamma are available in the separate experimental asset profile below; use classic for neutral comparison. Actual HD Mod settings and output remain unverified.

## Verok color profile

`video.bestnetColorProfile = "verok"` enables a texture-upload port of HeroesGL LEV_SAT and LEV_GAMMA_A, with equal-weight RGB mean, slider-to-factor mapping 4*saturation^2, and gamma exponent 1/(2*gamma)^3.32. Source: preserved MIT shader and Heroes3GL/ShaderProgram.cpp at d47b8a7ca2795809aba0fbf39357ad44c3dceffe. The preset uses 0.58 saturation and 0.5 gamma (neutral gamma), an experimental choice, not a recovered HD Mod setting. The port clamps before pow for numerical safety. Hue and input/output levels are not yet exposed, and the port is applied before texture blending rather than to the final frame. Original color keys and premultiplied-alpha fallback remain unchanged. Restart after selecting classic, vivid or verok. Exact final-frame equivalence is not established.

## Hue and Levels algorithm port (experimental branch)

The MIT-derived VerokColorMath.h now includes both hue polynomials and per-channel plus master input levels, gamma and output levels in original shader order. Neutral settings keep the existing asset profile behavior; the new controls are not yet exposed in the application. Invalid ranges use identity input mapping and gamma is bounded to avoid undefined arithmetic. Tests cover neutral RGB, channel permutations and level endpoints. Full-frame shader and visual validation remain outstanding.

## Persistent Verok controls

On this branch `video.bestnetVerok` stores integer-percent saturation, hue, master inputBlack/inputWhite/gamma/outputBlack/outputWhite, and the same five controls prefixed by red, green or blue (for example redGamma). Neutral values are 50 for saturation, hue and gamma, 0 for black, 100 for white. The experimental Verok preset defaults to saturation 58; all other controls are neutral. Restart for consistent rendering; the texture cache also tracks the quantized settings. No graphical panel or final-frame shader yet. Controls apply only to the verok profile and eligible texture uploads.

## CI optimization

The bestnet/ci-cache branch validates Conan home caching (keyed by dependency inputs), ccache object reuse, explicit native parallel build and a separate lightweight math-check workflow. The full workflow still creates a DMG by default; manual workflow dispatch can skip packaging when available. GitHub cache access is branch-scoped; the first successful build on the final integration branch must populate the cache there. This is compiler-output reuse, not a persistent Ninja build directory. No speedup is guaranteed until warm-cache measurements. Existing runs on other branches are not cancelled.

## BUILD 06 — Hermite diagnostics and geometry optimization

The existing two-pass renderer now uses indexed quads (four vertices rather than six per stripe) and offsets the cached vertical mesh instead of changing the backbuffer viewport. This retains the quintic sample positions and avoids viewport-induced state changes. Rate-limited stall logging measures frame interval, composition and cursor/present wall-clock time when a frame exceeds 100 ms. These are not GPU timestamps. Native fragment shader integration is still outstanding; no claim that this fixes the reported lag until runtime A/B tests. Existing Classic fallback remains available.

## BUILD 08 — terrain animation A/B and accurate FPS

The adventure settings `bestnetSynchronizedTerrain` (default true) bypass the upstream terrain-only tile redraw budget, so visible terrain/river palette phases can update in the same frame rather than draining over several frames. This may increase frame-time spikes on water-heavy maps; switch it off to restore upstream budgeting. Placeholder redraws may still lag. `bestnetTerrainFrameMs` (60–300 ms, default 180) adjusts only terrain/river step duration. The launcher Verok dialog exposes both controls. FramerateManager now keeps actual elapsed time for FPS while preserving the original 100 ms clamp for simulation consumers. Native shader, palette cache redesign and input-latency measurement are not implemented here. Test identical map, renderer, profile and resolution with synchronization on/off; compare 180 ms and 90 ms, and inspect stall logs. No measured improvement yet.

## BUILD 09 — stable terrain baseline and presentation state

Restore upstream 180 ms terrain animation and budgeted redraws; BUILD 08 experimental controls are removed and their stored values no longer affect rendering. Keep the window logical presentation unchanged during Hermite drawing, mapping cached vertical geometry into logical coordinates. Fractional presentation bounds fall back to normal composition. Existing two-pass algorithm and CPU color grading remain; native shader integration is not implemented. Existing overlay adds current and maximum frame time (rolling 60 samples). Settings scroll wheel is routed to the scroll area for value widgets; keyboard and direct manipulation remain. Runtime validation required, particularly letterbox/Retina rendering and scrolling. No claim of fixed lag or water animation.

## BUILD 10 — interaction profiler

`BESTNET PERF` lines in the standard client log report mouse down/up frames and frames with >=50 ms update+present time. Timings are CPU wall-clock: SDL event queue age, synchronous click handlers, first handler start to present return (not display scanout), lock wait, asset reclaim, engine update, dispatch, redraw, finishing, present, image texture hits/misses, CPU grading, texture creation, shared canvas uploads, deferred destruction. Counters cover instrumented paths on the main thread only. Categories may overlap. The overlay numerical FPS text refreshes at 4 Hz to reduce text cache churn. No terrain changes. Native Metal shader is not included; use logs to isolate the actual stall. The standard client log is the exportable diagnostic record, not a new export dialog.

## BUILD 11 — exact prepared color transform

The BUILD 10 logs identify CPU grading as the dominant repeated redraw stall (e.g. 536.35 ms of 574.16 ms). Prepare invariant hue, saturation and level parameters once per surface. Skip pow(x,1) for neutral gamma; non-neutral levels retain the reference formula. Regression test compares byte-exact results on 5 sampled RGB cubes (52^3 samples each). This is a CPU optimization, not a native Metal shader or a guarantee of eliminated stalls. HD Remastered vcmi-1.7 branch mod.json identifies version 0.2 and soft dependencies on HotA/WoG graphics patches; content/sprites/AVGwatr0.json specifies eight PNG frames (0..7). No missing frame proven, no terrain timing changes or mod modifications. Need isolated A/B with only HD Remastered enabled vs with HotA/WoG and source asset inspection to establish cause. Preserve existing profiler.

## BUILD 12 — exact bounded RGB color cache

Color quality is the primary development priority; animation corrections are secondary. Cache the exact RGB result of the existing Verok/Vivid transform across texture builds, with a 2 MiB direct-mapped cache per active grading thread. Profile/control changes invalidate the cache; collisions recompute the exact reference transform. Alpha, source images, mod resources and animation timing are unchanged. Added regression checks for repeated colors and profile/gamma changes. No native GPU shader or persistent disk texture cache yet. Runtime performance and color matching require validation. SDL Metal encoder integration remains separate due to render-state and color-space concerns.

## BUILD 13 — experimental native Metal final-frame profile

Opt-in `verok-metal` profile bypasses CPU per-asset grading (existing SDLImage profile mapping treats it as ungraded). Compose all layers to SDR SDL target, then use the native Metal encoder on a second SDL-owned target. The MSL fragment shader applies original quintic UV remapping (optional Hermite), hue, saturation and RGB/master levels in one draw; output is copied by SDL before the software cursor. Only Metal SDR unorm textures supported. If initialization or draw fails, standard ungraded composition/Hermite fallback is used; CPU Verok remains separately selectable. Runtime shader compiles on device; CI C++ build does not prove shader runtime correctness. No animation changes, no claim of reference color match. Sources: SDL_GetRenderMetalCommandEncoder, SDL_FlushRenderer, SDL_GetTextureProperties documentation; HeroesGL MIT shader. Native pipeline logging uses BESTNET METAL prefix.

## BUILD 14 — SDL 3.4.16 native Metal compatibility

BUILD 13 failed compiling the newer SDL_PROP_TEXTURE_METAL_TEXTURE_POINTER API. Confirmed the pinned SDL 3.4.16 backend source implements CVPixelBuffer IOSurface imports for ARGB8888 targets, with BGRA8Unorm in SDR sRGB, and commits the previous encoder on render target switches. Use an IOSurface-backed shared source and a native Metal shader-read view on the same renderer device; keep the output as an SDL render target. Retain the source buffer and native texture until reset. Reject unsupported output color spaces. No dependency upgrades, no CPU readback, no animation changes. Compile and runtime shader validation remain required.

## BUILD 15 — visible render path and trial HD color preset

Report the actual submitted rendering path (Metal GPU, Metal FALLBACK, Verok CPU, Vivid CPU, Classic; / H indicates Hermite requested in successful native pass or executed in the SDL pass) in the performance overlay. Route mode transitions and initialization failure details through the VCMI logGlobal logger so grep BESTNET METAL works on the standard client log, not just SDL logging. The overlay displays the preceding submitted frame; it does not prove GPU completion or pixel correctness. Add opt-in HD Color trial preset (63% saturation, 52% master gamma, otherwise existing defaults); no calibration claim. No animation changes. The previous preset remains unchanged. Validate with separately exported logs for each profile.

## BUILD 16 — Metal runtime shader compilation hotfix

BUILD 15 on Apple Silicon reported `Shader compilation failed: program_source:40:16: error: reference to 'level' is ambiguous`. Rename the MSL helper and both call sites to `bestnetApplyLevels` to avoid collision with Metal standard library identifiers. No changes to color math, presets, Hermite, or animation. Runtime shader validation remains necessary; successful C++ CI does not establish MSL runtime compilation success.

## BUILD 17 — balanced color trial and resource timing

Add opt-in HD Balanced preset (60% saturation, 51% master gamma) retaining prior presets and existing shader. This is a subjective trial, not measured matching to original HeroesGL. Split present CPU wall-clock into composition, cursor and SDL_RenderPresent (`compose`, `cursor`, `swap`). Add `BESTNET ASSET` slow-operation logs (>=15 ms) for bitmap load, sound load/decode and mixer start, music load/start on ordinary call paths, including outside main GUI frame. No instrumentation in real-time audio callbacks; no direct underrun measurement. No lock changes, no preloading or animation changes. Muted test and Classic/Hermite-off test still stuttered; diagnose before changing synchronization. Existing profile settings preserved.

## BUILD 18 — shader uniform preparation and presentation A/B

Prepare four gamma exponents once per draw on CPU rather than in every fragment, skipping neutral power evaluation. Same mathematical transform; floating-point rounding may differ. Keep the known working offscreen Metal path and previous presets. Add opt-in HD Reference trial (61 saturation, 51 gamma, master input 2–98; other controls unchanged), not calibrated against original. Drain pending texture destruction into a local batch under mutex, then destroy on GUI thread outside mutex. Report requested/effective VSync and target FPS at renderer initialization. Use existing VSync setting for controlled ON/OFF comparison; no forced change. No music cache, texture reuse, interfaceMutex redesign, command-buffer restructuring or animation modifications in this build. Runtime tests required.

## BUILD 19 — HD Fidelity trial

Add a separate opt-in HD Fidelity trial preset using existing Verok controls. Master: saturation 60, hue 50, input black/white 1/98, gamma 51, output 0/100. Red gamma 51; green gamma 49; blue input black 1 and gamma 50. Remaining channel controls neutral. Preserve HD Reference, previous presets, persisted settings, native Metal, Hermite and BUILD 18 optimizations unchanged. No shader or animation changes. The adjustments are intentionally small subjective trials, not a measured match to the original HD Mod; matching screenshots at the same resolution, scene and asset set are required for calibration. Save applies the selected controls, Cancel discards them. No performance changes in this build.

## BUILD 20 — HOTA Match trial and low-latency comparison

New opt-in HOTA Match preset: saturation 59, master gamma 51, input 1–98, red gamma 50, green gamma 49 and output white 99, blue gamma 49; other controls neutral. Subjective tuning based on nonidentical screenshots, not pixel matching. Preserve all prior presets and shader. Expose existing VSync setting as Low latency presentation checkbox in Verok dialog (restart needed, possible tearing, FPS cap unchanged). Log SDL_RenderPresent failures. Coalesce duplicate queued music requests to the same track/set while a fade is pending, avoiding repeated creation and resetting the fade; no decoded music cache. No changes to lock ownership, texture cache, animation timing or GPU command buffer. Runtime A/B required.

## BUILD 21 — bounded compressed music cache and netpack timing

Cache compressed music bytes in a per-handler 32 MiB LRU, individual files <=4 MiB. Active SDL streams own independent shared byte buffers and seek cursors, so eviction cannot invalidate active playback. Larger tracks stream from original source; decoding remains SDL mixer streaming, not cached PCM. First load is still synchronous and may cost more. Add slow netpack, DEF and animation frame scopes (>=15 ms); netpack timings include intentional animation/dialog waits and do not equal mutex hold duration. No change to lock ownership or shader/presets, no animation speed changes, no texture cache restructuring. Runtime tests required.

## BUILD 22 — reversible map transition isolation

Opt-in Diagnostic: skip map fades and teleport transitions in Graphics by Verok, default off. Reuse existing instant-event path for fades, bypass teleport snapshot and transition setup but preserve object updates and camera positioning. Do not remove waitForOngoingAnimations, change hero movement speed, water/tree animation, graphics presets or game-state locking. Restart for controlled A/B. 500 ms fade duration in upstream is intentional, not evidence of a freeze. This test isolates visual transitions, not every possible source of a stall.

## BUILD 23 — main-loop scheduling and task publication

Reduce maximum intentional adventure frame suppression from 100 ms to 16 ms. This keeps more regular GUI updates between hero steps, but may increase rendering load and contention. Fix SDL3 task publication ordering (enqueue before SDL_PushEvent), initialize event and log failed wake; queue-full/filtered-event recovery is not redesigned. Measure present-to-present CPU interval including prior logging, sleep and pre-frame event polling, and slow SDL user-event lock/task times. BESTNET GAP and BESTNET EVENT complement existing PERF. Restore original fades by unchecking BUILD 22 diagnostic switch; default remains off, existing saved setting is not overwritten. No changes to color, audio cache, animation duration or lock ownership. No claim of solving full stall without runtime test.

## BUILD 24 — restore frame pacing, cooperative GUI lock acquisition

Restore effective 100 ms adventure frame-skip limit in GameEngine.cpp without changing the central header. Keep BUILD 23 task publication fix and GAP logs. Acquire the interface mutex with try_lock at the frame boundary; when busy, defer frame update by 1 ms without touching game state, then retry. Preserve ownership for updateFrame, unlock before present as previously. This does not shorten a long network operation or guarantee smoothness; it avoids blocking at that particular GUI frame boundary. Input polling may still acquire the mutex synchronously. GAP skipped counts now include lock retries. Trace packet decode, replay record and before/state/after phases separately; phase timing includes intentional unlocks/waits, not exclusive mutex hold. No changes to color, audio or animation speed. Runtime validation required.

## BUILD 25 — four independent isolation switches

Graphics by Verok exposes audio mixer bypass (no MIX_Init/device; guards before music entry creation and memory-sound playback), nonblocking input poll (defer user event in order on mutex contention; skip immediate cosmetic mouse cursor update while busy), direct final-frame presentation (skip native Metal effects and Hermite but retain SDL_RenderPresent), and client replay recording bypass (disposable test game only; incomplete replay history; server recording unaffected). All off by default, Enable all four isolation tests sets the checkboxes, Save and restart. Original settings are retained; direct mode temporarily changes appearance. Not a complete SDL audio subsystem or GPU swap bypass. No claim of eliminating stalls. Runtime verification required.
