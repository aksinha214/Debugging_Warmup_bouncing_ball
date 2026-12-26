# Testing and debugging

## Run Tests

The Run Tests button uses a non-modal Qt dialog. The suite is synchronous and short; it does not execute memory-corruption probes, start another event loop, or access uninitialized values.

Expected initial report: **9 passed, 0 failed**.

## Supervisor object-inspection demonstration

1. Run the Desktop Debug configuration.
2. Open `src/Ball.cpp` and set a breakpoint in `Ball::moveAndReportCollision()`.
3. Click Resume.
4. Inspect the object in Qt Creator's Locals/Expressions view: `m_id`, `m_x`, `m_y`, `m_vx`, `m_vy`, and `m_bounds`.
5. Add condition `m_id == 9` (or `this->m_id == 9`, depending on the debugger expression context).
6. To demonstrate the bug intentionally, temporarily change the right-wall branch to assign a positive horizontal velocity for ball 9. Ball 9 will then fail to move back into the canvas.
7. Restore `m_vx = -std::abs(m_vx)` and verify that the ball bounces normally.

The delivered default code intentionally keeps all ten balls working correctly. Do not leave the fault in the submitted/demo build.

## Native-only memory examples

`MemoryErrorProbe` is a separate console target, excluded from Emscripten. Run one mode at a time under the native debugger only:

- `null`
- `out-of-bounds`
- `double-delete`
- `use-after-free`

Each is undefined behaviour. The result may differ by compiler and machine. Never run these modes in the GUI process or the WebAssembly application.
