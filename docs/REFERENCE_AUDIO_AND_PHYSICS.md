# Reference audio and physics notes

The user's Tone Matrix Studio source archive was inspected to identify the real collision sound implementation. The reference implementation in `Demos/BallDemoGUI.cpp` performs these operations:

1. Calls `AudioSystem::setSampleRate(44100)`.
2. Creates ten `StringInstrument` instances, one per ball.
3. Uses the frequency `baseFrequency * pow(2.0, ballId / 12.0)`.
4. Sets the corresponding `pendingCollisions[ballId]` atomic flag when that ball reports a wall collision.
5. In the audio pull callback, consumes the flag with `exchange(false)` and calls `pluck()` on that ball's instrument.
6. Mixes every instrument's `nextSample()`, multiplies by the volume gain and 5.0, then applies `tanh` before writing the output sample.

The old `StringInstrument` plucks a ring buffer with +0.05 in its first half and -0.05 in its second half. `nextSample()` returns the current sample, replaces it with `0.995 * (current + next) / 2.0`, and advances the cursor.

The new standalone project ports this core design, including the 4,000-frame pull-adapter block size, rather than using sine-wave oscillator beeps. It also keeps the previous demo's 20 ms / 50 FPS animation interval, ten balls, 55% starting volume, 220 Hz base pitch, and 100–800 Hz pitch slider range.

## Why the prior standalone version sounded different

The previous standalone ZIP created short sine tones with the browser `AudioContext` oscillator. Those beeps have a different waveform and decay envelope from the plucked-string sound. The new source removes that Web Audio oscillator path and uses Qt Multimedia's sample-stream output path for both Desktop and WebAssembly, matching the established Tone Matrix Studio code path. It requests the exact 44.1 kHz, mono, Float32 format; it does not silently swap to a different sample rate or waveform. It also listens for Qt WebAssembly's asynchronous `audioOutputsChanged` notification before retrying a pending audio start.

## Collision behaviour

The previous Bouncing Balls demo detects wall contacts with `Ball::moveAndReportCollision()`. Each ball's wall-contact event plucks its own instrument. This port follows the same event semantics. It does not add ball-to-ball collision audio, frame-level debounce, or repeated buzzes while a ball sits outside a wall.
