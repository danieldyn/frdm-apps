# Tilt and shake detector

Samples the accelerometer on a fixed timer and prints an event line when the board is tilted to a new face or shaken.

| Output | Meaning |
|--------|---------|
| `TILT <face>` | The axis pointing most along gravity changed to a non-level face and held for the debounce time. Faces are `+X`, `-X`, `+Y`, `-Y`, `-Z`. |
| `LEVEL` | The board returned to the level position (`+Z`, top face up) and held for the debounce time. The level position is the only state that prints `LEVEL`. A tilt from one non-level face to another prints `TILT` with the new face. |
| `SHAKE` | At least `APP_SHAKE_SPIKES` spikes occurred within `APP_SHAKE_WINDOW_MS`. |

## Boards

- **FRDM-MCXN236:** supported. Uses the on-board FXLS8974 accelerometer.
- **FRDM-MCXA156:** not supported as built. The board has no accelerometer, so the build stops with a `#error`. To support it, add an external accelerometer to an overlay in `boards/` and alias it as `accel0`.

## Build and run

From the workspace root (see the top-level README):

```
west build -b frdm_mcxn236 frdm-apps/tilt-shake-detector -d build/tilt-shake-detector-mcxn236 -p always
west flash -d build/tilt-shake-detector-mcxn236
```

Open the board's serial console at 115200 baud to see the output.

## Tuning

Set these in `prj.conf` or with `menuconfig`:

| Option | Default | Effect |
|--------|---------|--------|
| `APP_SAMPLE_RATE_HZ` | 100 | Accelerometer output rate and timer duration |
| `APP_TILT_DEBOUNCE_MS` | 200 | How long a new face must hold before `TILT` is reported |
| `APP_SHAKE_DELTA` | 8 | Spike threshold: sum of absolute X, Y, Z changes between samples, in m/s^2 |
| `APP_SHAKE_SPIKES` | 3 | Spikes needed for `SHAKE` |
| `APP_SHAKE_WINDOW_MS` | 600 | Spike window. After a `SHAKE`, spikes are ignored for the same length of time. |
