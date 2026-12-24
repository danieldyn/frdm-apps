# Shell-controlled device

A USB CDC ACM shell example for the FRDM-MCXN236 and FRDM-MCXA156. It provides a small remote-device workflow: identify the board, read its enabled sensors, and control its on-board LEDs.

The shell uses the MCU's USB device controller. It does not use the MCU-Link debug serial console.

## Commands

| Command | Description |
|---------|-------------|
| `device info` | Print the Zephyr board name and transport. |
| `device sensors` | Read every sensor enabled for the current board. |
| `device led <0\|1\|2> <on\|off\|toggle>` | Change an on-board LED. |

The FRDM-MCXN236 reports the on-board FXLS8974 accelerometer. The FRDM-MCXA156 reports its on-board P3T1755 ambient-temperature sensor. Zephyr's current board definitions alias an on-die temperature sensor but leave its devicetree node disabled, so this example deliberately does not enable or report it.

## Build and run

From the workspace root:

```
west build -b frdm_mcxn236 frdm-apps/shell-controlled-device \
  -d build/shell-controlled-device-mcxn236 -p always
west flash -d build/shell-controlled-device-mcxn236
```

For the FRDM-MCXA156, replace `frdm_mcxn236` with `frdm_mcxa156` in both commands.

Flash through the board's MCU-Link debug USB connector. To use the shell, connect the board's native MCU USB connector to the PC. It is a different connector from the MCU-Link debug connector.

If you have one USB cable, flash first, then move the cable from the MCU-Link connector to the native MCU USB connector. The device enumerates as a USB CDC ACM serial port, which can be opened like in the other examples.

## Example session

```
# Enter pressed in order to get the shell prompt
uart:~$ device info
board: frdm_mcxn236
USB CDC ACM shell
uart:~$ device sensors
accel [m/s^2]: X=0.012 Y=-0.031 Z=9.786
uart:~$ device led 1 toggle
```

Sensor output varies by board and environment.
