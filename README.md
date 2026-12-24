# frdm-apps

Several apps built and tested on two NXP FRDM boards: the FRDM-MCXN236 and the FRDM-MCXA156. The apps are built with Zephyr.

## Requirements

- Python 3.12
- A Zephyr west workspace created with `west init` and `west update`, following the official Zephyr getting-started guide. This repo lives inside that workspace.
- Zephyr SDK and the toolchain installed as described in that guide.

Tested with Python 3.12.16 and the Zephyr `main` branch from `west init` (VERSION 4.5.0).

## Layout

The workspace root contains the Zephyr checkout and its tools. This repo sits next to them:

```
frdm-examples/          # west workspace root (relative path ..)
  zephyr/, modules/     # managed by west
  build/                # west build output, not committed
  frdm-apps/            # this repo
    <app-name>/         # one folder per app
      CMakeLists.txt
      prj.conf
      boards/           # per-board overlays and configs
      src/
```

Each app folder is a standalone Zephyr application.

## Building an app

From the workspace root, with the Python environment and west available:

```
west build -b frdm_mcxn236 frdm-apps/<app-name> -d build/<app-name>-mcxn236 -p always
west build -b frdm_mcxa156 frdm-apps/<app-name> -d build/<app-name>-mcxa156 -p always
```

Flash and open the serial console with:

```
west flash -d build/<app-name>-mcxn236
picocom -b 115200 /dev/ttyACM0 # only an example, double check the name
```

## Apps

| App | Board(s) | Status |
|-----|----------|--------|
| [shell-controlled-device](shell-controlled-device/) | FRDM-MCXN236, FRDM-MCXA156 | Working on both boards. USB CDC ACM shell with LED control and board-specific sensor reads. |
| [tilt-shake-detector](tilt-shake-detector/) | FRDM-MCXN236 | Working on hardware. Tilt and shake events. Not supported on FRDM-MCXA156, which has no accelerometer. |
