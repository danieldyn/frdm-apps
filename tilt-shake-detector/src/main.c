/*
 * Tilt and shake detector using the accelerometer on the FRDM-MCXN236.
 *
 * The accelerometer is sampled at CONFIG_APP_SAMPLE_RATE_HZ on a fixed timer.
 * Events are printed one per line:
 * TILT <face>: the axis pointing most along gravity changed and held.
 * LEVEL: the board returned to the level position (+Z) and held.
 * SHAKE: enough large sample-to-sample changes in a short window.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#if !DT_NODE_EXISTS(DT_ALIAS(accel0))
#error "This app needs an accelerometer aliased as accel0. Build for frdm_mcxn236."
#endif

#define ACCEL_NODE DT_ALIAS(accel0)
#define SAMPLE_PERIOD_MS (MSEC_PER_SEC / CONFIG_APP_SAMPLE_RATE_HZ)

/* Acceleration is stored in micro m/s^2, so the math stays in integers. */
#define MICRO_UNITS 1000000
#define SHAKE_DELTA_MICRO (CONFIG_APP_SHAKE_DELTA * MICRO_UNITS)

struct accel_sample {
	int32_t x;
	int32_t y;
	int32_t z;
};

enum face {
	FACE_PLUS_X,
	FACE_MINUS_X,
	FACE_PLUS_Y,
	FACE_MINUS_Y,
	FACE_PLUS_Z,
	FACE_MINUS_Z,
};

static const char *const face_names[] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z"};

static struct {
	bool initialised;
	enum face stable;
	enum face candidate;
	int64_t candidate_since;
} tilt;

static struct {
	int spikes;
	int64_t window_start;
	int64_t blocked_until;
} shake;

static int32_t to_micro(const struct sensor_value *val)
{
	return val->val1 * MICRO_UNITS + val->val2;
}

static int read_accel(const struct device *dev, struct accel_sample *sample)
{
	struct sensor_value x, y, z;
	int ret;

	ret = sensor_sample_fetch(dev);
	if (ret < 0) {
		return ret;
	}

	ret = sensor_channel_get(dev, SENSOR_CHAN_ACCEL_X, &x);
	if (ret < 0) {
		return ret;
	}

	ret = sensor_channel_get(dev, SENSOR_CHAN_ACCEL_Y, &y);
	if (ret < 0) {
		return ret;
	}

	ret = sensor_channel_get(dev, SENSOR_CHAN_ACCEL_Z, &z);
	if (ret < 0) {
		return ret;
	}

	sample->x = to_micro(&x);
	sample->y = to_micro(&y);
	sample->z = to_micro(&z);

	return 0;
}

/* The face whose axis has the largest share of gravity is the one facing up. */
static enum face orientation_of(const struct accel_sample *sample)
{
	int32_t ax = abs(sample->x);
	int32_t ay = abs(sample->y);
	int32_t az = abs(sample->z);

	if (ax >= ay && ax >= az) {
		return sample->x >= 0 ? FACE_PLUS_X : FACE_MINUS_X;
	}

	if (ay >= az) {
		return sample->y >= 0 ? FACE_PLUS_Y : FACE_MINUS_Y;
	}

	return sample->z >= 0 ? FACE_PLUS_Z : FACE_MINUS_Z;
}

static void check_tilt(const struct accel_sample *sample, int64_t now)
{
	enum face face = orientation_of(sample);

	if (!tilt.initialised) {
		tilt.initialised = true;
		tilt.stable = face;
		tilt.candidate = face;
		tilt.candidate_since = now;
		return;
	}

	if (face != tilt.candidate) {
		/* A new orientation starts its debounce timer. */
		tilt.candidate = face;
		tilt.candidate_since = now;
		return;
	}

	if (face != tilt.stable && now - tilt.candidate_since >= CONFIG_APP_TILT_DEBOUNCE_MS) {
		tilt.stable = face;
		if (face == FACE_PLUS_Z) {
			printk("LEVEL\n");
		} else {
			printk("TILT %s\n", face_names[face]);
		}
	}
}

static void check_shake(const struct accel_sample *cur, const struct accel_sample *prev,
			int64_t now)
{
	int32_t change = abs(cur->x - prev->x) + abs(cur->y - prev->y) + abs(cur->z - prev->z);

	if (now < shake.blocked_until || change < SHAKE_DELTA_MICRO) {
		return;
	}

	if (shake.spikes == 0 || now - shake.window_start > CONFIG_APP_SHAKE_WINDOW_MS) {
		shake.spikes = 0;
		shake.window_start = now;
	}

	shake.spikes++;
	if (shake.spikes >= CONFIG_APP_SHAKE_SPIKES) {
		printk("SHAKE\n");
		shake.spikes = 0;
		shake.blocked_until = now + CONFIG_APP_SHAKE_WINDOW_MS;
	}
}

/* The timer for the main thread. */
K_SEM_DEFINE(sample_ready, 0, 1);

static void sample_timer_expired(struct k_timer *timer)
{
    /* Only gives the semaphore, but still needs to match the expected signature */
	ARG_UNUSED(timer);

	k_sem_give(&sample_ready);
}

K_TIMER_DEFINE(sample_timer, sample_timer_expired, NULL);

int main(void)
{
	const struct device *const accel = DEVICE_DT_GET(ACCEL_NODE);
	const struct sensor_value odr = {.val1 = CONFIG_APP_SAMPLE_RATE_HZ, .val2 = 0};
	struct accel_sample prev, cur;
	int64_t now;
	int ret;

	if (!device_is_ready(accel)) {
		printk("%s: device not ready\n", accel->name);
		return -ENODEV;
	}

	/* The FXLS8974 driver only accepts SENSOR_CHAN_ALL for attributes. */
	ret = sensor_attr_set(accel, SENSOR_CHAN_ALL, SENSOR_ATTR_SAMPLING_FREQUENCY, &odr);
	if (ret < 0) {
		printk("%s: failed to set sample rate: %d\n", accel->name, ret);
		return ret;
	}

	ret = read_accel(accel, &cur);
	if (ret < 0) {
		printk("%s: sensor read failed: %d\n", accel->name, ret);
		return ret;
	}

	printk("Tilt and shake detector running at %d Hz\n", CONFIG_APP_SAMPLE_RATE_HZ);

	check_tilt(&cur, k_uptime_get());
	prev = cur;

	k_timer_start(&sample_timer, K_MSEC(SAMPLE_PERIOD_MS), K_MSEC(SAMPLE_PERIOD_MS));

	while (true) {
		k_sem_take(&sample_ready, K_FOREVER);

		ret = read_accel(accel, &cur);
		if (ret < 0) {
			printk("%s: sensor read failed: %d\n", accel->name, ret);
			return ret;
		}

		now = k_uptime_get();
		check_shake(&cur, &prev, now);
		check_tilt(&cur, now);
		prev = cur;
	}

	return 0;
}
