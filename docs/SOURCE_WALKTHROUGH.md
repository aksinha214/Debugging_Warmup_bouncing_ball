# Source Walkthrough

## `src/Ball.h` and `src/Ball.cpp`

- `BallBounds` defines the legal rectangular simulation area.
- `Ball::Diameter` is 50 logical pixels, matching the previous Tone Matrix Studio ball model.
- The random constructor assigns an ID, a legal top-left position and independent integer velocities from -5 to +5.
- The second constructor creates controlled positions for test cases.
- `moveAndReportCollision()` first adds `m_vx` and `m_vy` to the position.
- The right and bottom legal coordinates subtract the 50-pixel diameter, ensuring the complete circle stays in bounds.
- At a wall, the position is clamped and only the velocity component perpendicular to that wall is reversed.
- The method returns `true` on the impact frame only. Since the ball is clamped and moves inward on the next frame, it does not generate repeated contact events while stuck outside.
- `isInsideBounds()` is used by the test suite to verify the invariant.

## `src/StringInstrument.h` and `src/StringInstrument.cpp`

- One instrument is constructed for each ball.
- Its ring-buffer length is `int(sampleRate / frequencyHz)`.
- `pluck()` writes +0.05 into the first half and -0.05 into the second half, then resets the cursor.
- `nextSample()` saves the current sample, replaces the current ring-buffer entry with `0.995 * (current + next) / 2`, advances the cursor with wrap-around, and returns the saved sample.
- This is the same Karplus–Strong update used by the previous Tone Matrix Studio `StringInstrument`.
- `collisionVoiceFrequency(base, id)` implements `base * 2^(id/12)`, so each ball has its own pitch.

## `src/AudioOutput.h` and `src/AudioOutput.cpp`

- `AudioOutput::prepare()` selects the default output device.
- It first requests 44,100 Hz, mono, floating-point samples, the same format as the previous project's audio stream.
- If the device does not support that exact format, it selects the device's preferred format and the sample-rate value is passed to the string instruments.
- `AudioReadDevice` adapts a C++ callback to the `QIODevice` pull interface used by `QAudioSink`.
- `readData()` asks the callback for sample frames, clamps each mixed sample to [-1, +1], and converts it to the output device's sample format.
- `AudioOutput::stop()` stops and deletes the sink before deleting the stream device it reads from.

## `src/BouncingBallsWidget.cpp`

- The timer interval is 20 ms, approximately 50 frames per second.
- Ten balls are created with IDs 0–9.
- The fixed random seed makes the initial run and sequence of resets reproducible.
- `advanceFrame()` updates each ball. When a ball reports a wall impact, it sets only that ball's atomic pending-collision flag.
- There is deliberately no ball-to-ball audio path, because the previous Tone Matrix Studio Bouncing Balls demo generated collision notes from wall impacts.
- `startAudio()` prepares the output, creates ten plucked-string voices and starts the Qt Multimedia stream.
- The audio callback checks each atomic event with `exchange(false)`, plucks the corresponding voice, sums all ten voices, applies volume and then `tanh(mixed * gain * 5.0)`.
- `stopAudio()` stops the audio sink before silencing the string buffers and clearing pending events.

## `src/MainWindow.cpp`

- Creates only the two main top-left buttons: Run Tests and Bouncing Balls.
- Adds the Resume/Pause toggle, Stop, Reset and Collision sound checkbox at the right.
- Adds Collision volume, Base pitch and status at the bottom.
- Connects all controls using Qt signals and slots.
- The Run Tests handler runs the safe test suite and opens a non-modal QDialog using `show()`; it never calls `exec()` or opens a blocking QMessageBox.

## `src/DebugTests.cpp`

Nine independent checks are run:
1. array bounds and known initialized values;
2. visible balls are exactly IDs 0–9;
3. free movement;
4. right-wall bounce and one-frame collision event;
5. bottom-wall bounce;
6. top-left corner bounce;
7. ten balls remain inside the canvas over 10,000 frames;
8. Karplus–Strong pluck and decay;
9. semitone pitch assignment for the ball voices.

The tests are safe and do not intentionally dereference invalid memory or read uninitialized values.
