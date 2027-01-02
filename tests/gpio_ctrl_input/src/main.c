#include <errno.h>

#include <zephyr/drivers/gpio/gpio_utils.h>
#include <zephyr/ztest.h>

#include <kfsw/modules/gpio_ctrl.h>
#include <kfsw/services/parameter.h>

#define SETTLE_MS (CONFIG_KFSW_GPIO_CTRL_DEBOUNCE_MS + 5)
static const struct gpio_driver_config config = {.port_pin_mask = BIT(0)};
static struct gpio_driver_data data;
static sys_slist_t callbacks;
static unsigned int reads;
static unsigned int failures;
static bool bounce;
static bool high;

static int configure(const struct device *dev, gpio_pin_t pin, gpio_flags_t flags)
{
	return pin == 0 && (flags & GPIO_INPUT) ? 0 : -EINVAL;
}

static int enable_irq(const struct device *dev, gpio_pin_t pin, enum gpio_int_mode mode,
		      enum gpio_int_trig trigger)
{
	/* A transition between the first sample and IRQ enable has no callback. */
	high = true;
	return mode == GPIO_INT_MODE_EDGE && trigger == GPIO_INT_TRIG_BOTH ? 0 : -EINVAL;
}

static int manage(const struct device *dev, struct gpio_callback *cb, bool set)
{
	return gpio_manage_callback(&callbacks, cb, set);
}

static int sample(const struct device *dev, gpio_port_value_t *value)
{
	reads++;
	if (failures != 0U) {
		failures--;
		return -EIO;
	}
	*value = high;
	if (bounce) {
		/* The captured high level went away before the read returned. */
		bounce = false;
		high = false;
		gpio_fire_callbacks(&callbacks, dev, BIT(0));
	}
	return 0;
}

static DEVICE_API(gpio, api) = {
	.pin_configure = configure,
	.pin_interrupt_configure = enable_irq,
	.manage_callback = manage,
	.port_get_raw = sample,
};
DEVICE_DT_DEFINE(DT_NODELABEL(port), NULL, NULL, &data, &config, POST_KERNEL,
		 CONFIG_KERNEL_INIT_PRIORITY_DEVICE, &api);

static void edge(bool active)
{
	high = active;
	gpio_fire_callbacks(&callbacks, DEVICE_DT_GET(DT_NODELABEL(port)), BIT(0));
	k_msleep(SETTLE_MS);
}

static void check_sample(uint8_t expected)
{
	struct kfsw_param_value value;
	struct kfsw_gpio_ctrl_info info;
	int result = kfsw_gpio_ctrl_get("door", &info);

	if (expected == UINT8_MAX) {
		zassert_equal(result, -EIO);
	} else {
		zassert_ok(result);
		zassert_equal(info.active, expected);
	}
	zassert_ok(kfsw_param_get("gpio_door", &value));
	zassert_equal(value.scalar.u8, expected);
}

static void *setup(void)
{
	const struct kfsw_param_definition_set *const sets[] = {&kfsw_gpio_ctrl_param_definitions};
	zassert_ok(kfsw_param_init(sets, ARRAY_SIZE(sets)));
	zassert_ok(kfsw_gpio_ctrl_init());
	check_sample(0);
	k_msleep(SETTLE_MS);
	check_sample(1);
	zassert_equal(reads, 2);
	return NULL;
}

static void reset_input(void *fixture)
{
	failures = 0;
	bounce = false;
	edge(false);
	check_sample(0);
	reads = 0;
}

ZTEST(gpio_input, test_transient_fault_recovers_without_another_edge)
{
	failures = 1;
	edge(true);
	check_sample(UINT8_MAX);
	k_msleep(150);
	check_sample(1);
	zassert_equal(reads, 2);
}

ZTEST(gpio_input, test_permanent_fault_limits_retries_and_accepts_a_later_edge)
{
	failures = 10;
	edge(true);
	k_msleep(400);
	check_sample(UINT8_MAX);
	zassert_equal(reads, 2);
	failures = 0;
	edge(false);
	check_sample(0);
}

ZTEST(gpio_input, test_interrupt_during_read_discards_unstable_sample)
{
	bounce = true;
	edge(true);
	check_sample(0);
	k_msleep(SETTLE_MS);
	check_sample(0);
	zassert_equal(reads, 2);
}

ZTEST(gpio_input, test_new_edge_supersedes_retry)
{
	failures = 1;
	edge(true);
	check_sample(UINT8_MAX);
	edge(false);
	check_sample(0);
	k_msleep(150);
	zassert_equal(reads, 2);
}

ZTEST_SUITE(gpio_input, NULL, setup, reset_input, NULL, NULL);
