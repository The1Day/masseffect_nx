# android32 Switch interfaces for the Mass Effect adapter

This note records the interfaces in the pinned runtime at
`50b352cfcf5979026789c25c85d058f55acb2b62`. It is an API map, not an implementation claim.

## Audio output — `source/rt_audout.h`

The runtime's device output is:
- 48,000 Hz;
- stereo signed 16-bit PCM;
- `RT_AUDOUT_FRAMES` frames per submitted buffer (default 1,024);
- three queued buffers (default 64 ms of queued audio).

The adapter can:
- open/query the output with `rt_audout_open()` and `rt_audout_rate()`;
- submit one interleaved stereo buffer with blocking `rt_audout_submit()`;
- cancel a blocked submit during shutdown with `rt_audout_cancel()`;
- stop/reopen with `rt_audout_close()`.

The runtime also offers a fill-callback pump (`rt_audout_pump_start`, `rt_audout_pause`, `rt_audout_pump_stop`). Only one thread submits buffers directly.

The Mass Effect native reference initializes its Android AudioTrack adapter for stereo PCM16 at 44.1 kHz. Therefore the Mass Effect-side AudioTrack/AudioCore shim must preserve the engine's 44.1 kHz contract and convert/resample into the runtime's 48 kHz output buffers, or otherwise establish a tested compatible path. Do not simply pass the engine's 44.1 kHz samples into a 48 kHz queue and label them 48 kHz.

## Controller input — `source/rt_pad.h`

The runtime supplies HID sampling; the game port owns the action mapping.

- Configure player slots using `rt_pad_setup(max_players, handheld)`.
- Read one controller with `rt_pad_slot(PadState *, slot)`.
- Use `rt_pad_read(PadState *, float sticks[4])` for button mask plus four normalized stick axes (left X/Y, right X/Y; each -1..1, Y up).
- `RT_PAD_HANDHELD` identifies the attached handheld Joy-Cons.
- Helpers cover an individual Joy-Con held sideways.

For Mass Effect, convert the HID state into the Gamepad build's own JNI callbacks. A key-only implementation is insufficient because the Gamepad APK has a dedicated generic-motion callback for the virtual gamepad.

## Window — `source/rt_window.h`

The runtime owns the Horizon window:
- `dcr_window_size(&w, &h)` reads the current render dimensions;
- `dcr_window_set_size(w, h)` sets a valid render size before engine initialization;
- `dcr_window_prepare()` prepares the default window before EGL creates its surface.

The default is 1280×720, adjustable through the runtime's [display] resolution configuration. Renderer setup and presentation should use the runtime window/EGL path rather than a second window or EGL implementation.

## Applet lifecycle — `source/rt_applet.h`

The shared runtime expects a port-owned frame loop to call `rt_applet_poll()` once per frame. The canonical lifecycle is:

```c
while (!rt_exit_requested() && appletMainLoop()) {
    rt_applet_poll();
    if (!rt_focused()) {
        svcSleepThread(50000000ll);
        continue;
    }
    /* poll input, run the game frame, present */
}
rt_applet_stop();
```

The adapter may implement weak callbacks:
- `port_focus_lost()`: pause game/audio and save state if appropriate;
- `port_focus_gaining()`: resynchronize clocks/resources before focus returns;
- `port_focus_gained()`: resume game/audio;
- `port_process_frozen(count)`: handle HOME/sleep freezes;
- `port_watchdog_hold()`: signal intentional frame-loop stalls.

These are not optional decorations: lifecycle handling is required for HOME menu, system overlays, suspend and resume.

## Integration rule

The runtime supplies the platform facilities and lifecycle signals. Mass Effect-specific code translates them into the Android/JNI behavior the game expects. Keep all Android game state and Switch platform state on their respective sides of this boundary.
