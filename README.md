# CS106B Bouncing Balls — Reference-Matched Qt Project

This is a standalone Qt Widgets version of the Bouncing Balls demonstration from the user's Tone Matrix Studio project. It keeps only the **Run Tests** and **Bouncing Balls** main toolbar buttons, the transport controls, the sound checkbox, and the two bottom sliders.

## Audio: deliberately restored from Tone Matrix Studio

The previous project did not use a sine-beep collision effect. Its Bouncing Balls demo used:

- Qt Multimedia `QAudioSink` with a pull-based `QIODevice` sample adapter;
- mono floating-point audio at exactly 44,100 samples/second (the project reports an audio-format error rather than silently changing the reference sound format);
- ten `StringInstrument` voices, one per ball;
- Karplus–Strong pluck excitation (+0.05 in the first half of the ring buffer, -0.05 in the second half);
- per-ball voice tuning `basePitch * 2^(ballId / 12)`;
- one atomic pending-pluck flag per ball, consumed by the audio callback;
- sample mixing, volume gain, and `tanh(mixed * gain * 5.0)` soft limiting.

The new project follows that same sample-generation and mixing design. Wall impacts trigger the voice belonging to the ball that hit the wall. It intentionally does not add a generic sine oscillator or new ball-to-ball collision sound.

## Controls

- **Run Tests:** opens a non-modal test report. It checks the visible ball IDs, wall reflection, array values, pluck samples and per-ball pitch mapping. It does not run memory-corruption examples.
- **Bouncing Balls:** selects/focuses the simulation area.
- **Resume / Pause:** toggles the 20 ms timer (50 FPS) and starts/stops the audio stream with the simulation.
- **Stop:** clears the balls and stops audio. Resume becomes Start.
- **Reset:** creates a fresh set of ten balls and leaves the simulation paused.
- **Collision sound:** enables/disables wall-impact plucks.
- **Collision volume:** 0–100%, default 55%.
- **Base pitch (Hz):** 100–800 Hz, default 220 Hz.

The ten balls use IDs 0–9 and 50-pixel logical diameter, matching the prior Ball model. They are placed randomly within the canvas using a fixed-seed generator, so the sequence of resets is reproducible. All balls are clamped inside the legal bounds and correctly reverse velocity at each wall. There is no deliberately stuck ball in the normal application.

## Requirements

- Qt 6.12.1 with **Widgets and Multimedia** installed for the selected kit;
- Qt Creator and CMake;
- Emscripten 5.0.5 for WebAssembly;
- Desktop Qt 6.12.1 MinGW 64-bit for native debugger demonstrations.

The WebAssembly target intentionally uses the same Qt Multimedia `QAudioSink` + `QIODevice` architecture and exact 44.1 kHz mono Float format as the previous project. It does not replace it with browser-generated sine tones. Qt documents that WebAssembly audio output-device enumeration is asynchronous; the app listens for `audioOutputsChanged` and retries a pending start. Use the same WebAssembly Multi-threaded kit that successfully built the Tone Matrix Studio. If Qt Creator reports that Multimedia is missing for that kit, install the Multimedia module for that exact Qt target before configuring this project.

## Open in Qt Creator — WebAssembly

1. Extract the ZIP to a new path, e.g. `P:\Supervisor_MAM\SUP_Assignments\CS106B_Bouncing_Balls_ReferenceMatch`.
2. Open `CMakeLists.txt` in Qt Creator.
3. Select **Qt 6.12.1 WebAssembly Multi-threaded**.
4. Select **Debug**.
5. Use a fresh build directory outside the source folder, e.g. `P:\Supervisor_MAM\SUP_Assignments\CS106B_Bouncing_Balls_ReferenceMatch_build\WebAssembly_Multi_threaded_Debug`.
6. Click **Configure Project**.
7. Confirm CMake finds both `Qt6::Widgets` and `Qt6::Multimedia`.
8. Build the `BouncingBalls` target and run it in the configured browser.
9. Click **Resume** once to start the animation and initialize the audio output from a user gesture.
10. Qt WebAssembly discovers audio devices asynchronously. Normally the output is ready by the time you click Resume. If the status says the audio device is still initializing, wait for device initialization, then click Pause and Resume once more.
11. Wait for a wall impact. With Collision sound checked, you should hear the plucked-string tone.

Do not use an old build directory from the previous package. Qt Creator must reconfigure from this ZIP's CMakeLists.

## Also create a Desktop Debug build

Configure the same source using **Desktop Qt 6.12.1 MinGW 64-bit / Debug**, with a separate build directory. Use that native target for C++ breakpoints, `this` inspection and the native-only `MemoryErrorProbe` examples.

## Run Tests behavior

`Run Tests` calls `runWarmupTests()` and opens a **non-modal** report using `QDialog::show()`. It never calls `QDialog::exec()` or a blocking QMessageBox. The GUI remains active. Expected result on the initial screen: **9 passed, 0 failed**.

The report contains nine checks:
1. initialized array values and correct bounds;
2. ten visible balls with IDs 0–9;
3. ordinary free movement;
4. right-wall reflection and separation;
5. bottom-wall reflection;
6. top-left corner reflection;
7. ten-ball boundary stress over 10,000 simulated frames;
8. Karplus–Strong pluck waveform and decay;
9. per-ball semitone voice tuning.

## Debugging exercise

Set a breakpoint on the first executable line of `Ball::moveAndReportCollision()`. Inspect `this`, `m_id`, `m_x`, `m_y`, `m_vx`, and `m_vy`. Set a conditional breakpoint for `m_id == 9` to inspect only ball 9. The delivered application has correct wall reflection. To demonstrate a defect and fix live, temporarily change the right-wall velocity update from `-std::abs(m_vx)` to `+std::abs(m_vx)` for `m_id == 9`, reproduce the stuck ball, inspect the object's state, then restore the correct negative sign.

## Important verification boundary

The package is source-reviewed and the Qt-independent code/test suite is compiled and executed in the preparation environment. This environment does not contain the user's Qt 6.12.1 WebAssembly SDK, so it cannot produce a genuine Qt WebAssembly build or verify physical speaker output. A successful CMake configure/build and browser sound test on the user's kit remain required. No claim of completed device-level verification is made.

## Vercel deployment

See `VERCEL_DEPLOY_GUIDE_ENGLISH.md`. Build the Qt 6.12.1 WebAssembly Multi-threaded **Release** target locally, prepare a clean static upload folder with `deployment/prepare-vercel-upload.ps1`, then publish that folder through Vercel Drop. The preparation script adds the COOP/COEP headers required by Qt's multi-threaded WebAssembly runtime.
