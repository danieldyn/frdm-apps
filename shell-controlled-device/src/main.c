/*
 * A shell-controlled device for FRDM-MCXN236 and FRDM-MCXA156 boards.
 */

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>

#define LED_COUNT 3

static const struct gpio_dt_spec leds[LED_COUNT] = {
	GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(led2), gpios),
};

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(die_temp0))
static const struct device *const die_temp = DEVICE_DT_GET(DT_ALIAS(die_temp0));
#endif

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(ambient_temp0))
static const struct device *const ambient_temp = DEVICE_DT_GET(DT_ALIAS(ambient_temp0));
#endif

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(accel0))
static const struct device *const accel = DEVICE_DT_GET(DT_ALIAS(accel0));
#endif

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(die_temp0)) || DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(ambient_temp0))
static int print_temperature(const struct shell *sh, const char *name, const struct device *dev)
{
	struct sensor_value temperature;
	int ret;

	if (!device_is_ready(dev)) {
		shell_error(sh, "%s: device not ready", name);
		return -ENODEV;
	}

	ret = sensor_sample_fetch(dev);
	if (ret < 0) {
		shell_error(sh, "%s: sample fetch failed: %d", name, ret);
		return ret;
	}

	ret = sensor_channel_get(dev, SENSOR_CHAN_AMBIENT_TEMP, &temperature);
	if (ret < 0) {
		shell_error(sh, "%s: channel read failed: %d", name, ret);
		return ret;
	}

	shell_print(sh, "%s: %lld.%03lld C", name, sensor_value_to_milli(&temperature) / 1000,
		    llabs(sensor_value_to_milli(&temperature) % 1000));

	return 0;
}
#endif

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(accel0))
static int print_accel(const struct shell *sh)
{
	struct sensor_value values[3];
	static const enum sensor_channel channels[] = {
		SENSOR_CHAN_ACCEL_X,
		SENSOR_CHAN_ACCEL_Y,
		SENSOR_CHAN_ACCEL_Z,
	};
	int ret;

	if (!device_is_ready(accel)) {
		shell_error(sh, "%s: device not ready", accel->name);
		return -ENODEV;
	}

	ret = sensor_sample_fetch(accel);
	if (ret < 0) {
		shell_error(sh, "%s: sample fetch failed: %d", accel->name, ret);
		return ret;
	}

	for (size_t i = 0; i < ARRAY_SIZE(channels); i++) {
		ret = sensor_channel_get(accel, channels[i], &values[i]);
		if (ret < 0) {
			shell_error(sh, "%s: %c-axis read failed: %d", accel->name, 'X' + i, ret);
			return ret;
		}
	}

	shell_print(sh, "accel [m/s^2]: X=%lld.%03lld Y=%lld.%03lld Z=%lld.%03lld",
		    sensor_value_to_milli(&values[0]) / 1000,
		    llabs(sensor_value_to_milli(&values[0]) % 1000),
		    sensor_value_to_milli(&values[1]) / 1000,
		    llabs(sensor_value_to_milli(&values[1]) % 1000),
		    sensor_value_to_milli(&values[2]) / 1000,
		    llabs(sensor_value_to_milli(&values[2]) % 1000));

	return 0;
}
#endif

static int cmd_device_info(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "board: %s", CONFIG_BOARD);
	shell_print(sh, "USB CDC ACM shell");

	return 0;
}

static int cmd_device_sensors(const struct shell *sh, size_t argc, char **argv)
{
#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(die_temp0)) || DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(ambient_temp0))
	int ret;
#endif

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(die_temp0))
	ret = print_temperature(sh, "die temperature", die_temp);
	if (ret < 0) {
		return ret;
	}
#endif

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(ambient_temp0))
	ret = print_temperature(sh, "ambient temperature", ambient_temp);
	if (ret < 0) {
		return ret;
	}
#endif

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(accel0))
	return print_accel(sh);
#else
	return 0;
#endif
}

static int cmd_device_led(const struct shell *sh, size_t argc, char **argv)
{
	char *end;
	long number;
	int ret;

	ARG_UNUSED(argc);

	number = strtol(argv[1], &end, 10);
	if (*argv[1] == '\0' || *end != '\0' || number < 0 || number >= LED_COUNT) {
		shell_error(sh, "LED must be 0, 1, or 2");
		return -EINVAL;
	}

	if (strcmp(argv[2], "on") == 0) {
		ret = gpio_pin_set_dt(&leds[number], 1);
	} else if (strcmp(argv[2], "off") == 0) {
		ret = gpio_pin_set_dt(&leds[number], 0);
	} else if (strcmp(argv[2], "toggle") == 0) {
		ret = gpio_pin_toggle_dt(&leds[number]);
	} else {
		shell_error(sh, "action must be on, off, or toggle");
		return -EINVAL;
	}

	if (ret < 0) {
		shell_error(sh, "LED %ld: operation failed: %d", number, ret);
	}

	return ret;
}

SHELL_STATIC_SUBCMD_SET_CREATE(
	sub_device,
	SHELL_CMD_ARG(info, NULL, "Print board and transport information", cmd_device_info, 1, 0),
	SHELL_CMD_ARG(sensors, NULL, "Read all sensors available on this board", cmd_device_sensors,
		      1, 0),
	SHELL_CMD_ARG(led, NULL, "Set LED state", cmd_device_led, 3, 0), SHELL_SUBCMD_SET_END);
SHELL_CMD_REGISTER(device, &sub_device, "FRDM device commands", NULL);

int main(void)
{
	for (size_t i = 0; i < ARRAY_SIZE(leds); i++) {
		if (!gpio_is_ready_dt(&leds[i])) {
			return -ENODEV;
		}

		if (gpio_pin_configure_dt(&leds[i], GPIO_OUTPUT_INACTIVE) < 0) {
			return -EIO;
		}
	}

	return 0;
}
