#include <errno.h>

#include <zephyr/drivers/gpio/gpio_emul.h>
#include <zephyr/ztest.h>

#include <kfsw/modules/gpio_ctrl.h>
#include <kfsw/services/parameter.h>

static const struct gpio_dt_spec enable = GPIO_DT_SPEC_GET(DT_NODELABEL(enable), gpios);
static bool fail_write;

int __real_gpio_ctrl_drive(const struct gpio_dt_spec *pin, bool active);

int __wrap_gpio_ctrl_drive(const struct gpio_dt_spec *pin, bool active)
{
	return fail_write ? -EIO : __real_gpio_ctrl_drive(pin, active);
}

#if DT_GPIO_PIN(DT_NODELABEL(enable), gpios) == DT_GPIO_PIN(DT_NODELABEL(door), gpios)
ZTEST(gpio_ctrl, test_duplicate_pin_fails_closed)
{
	zassert_equal(kfsw_gpio_ctrl_init(), -EADDRINUSE);
	zassert_equal(kfsw_gpio_ctrl_set("enable", true), -EACCES);
	gpio_flags_t flags;
	zassert_ok(gpio_emul_flags_get_dt(&enable, &flags));
	zassert_equal(flags & (GPIO_OUTPUT | GPIO_INPUT), 0);
}
#else
static const struct gpio_dt_spec door = GPIO_DT_SPEC_GET(DT_NODELABEL(door), gpios);
static const struct gpio_dt_spec lock = GPIO_DT_SPEC_GET(DT_NODELABEL(lock), gpios);

static void check_value(const char *name, uint8_t expected)
{
	struct kfsw_param_value value;

	zassert_ok(kfsw_param_get(name, &value));
	zassert_equal(value.type, KFSW_PARAM_U8);
	zassert_equal(value.scalar.u8, expected);
}

static void *setup(void)
{
	const struct kfsw_param_definition_set *const tables[] = {
		&kfsw_gpio_ctrl_param_definitions};
	struct kfsw_gpio_ctrl_info info;

	zassert_ok(kfsw_param_init(tables, ARRAY_SIZE(tables)));
	zassert_equal(kfsw_gpio_ctrl_get("enable", &info), -EACCES);
	zassert_equal(kfsw_gpio_ctrl_set("enable", true), -EACCES);
	check_value("gpio_enable", UINT8_MAX);
	zassert_ok(kfsw_gpio_ctrl_init());
	zassert_equal(gpio_emul_output_get_dt(&enable), 0);
	check_value("gpio_enable", 1);
	return NULL;
}

ZTEST(gpio_ctrl, test_only_enabled_lines_have_stable_offsets)
{
	const struct kfsw_param_definition_set *table = &kfsw_gpio_ctrl_param_definitions;

	zassert_equal(table->table, 68);
	zassert_equal(table->count, 3);
	zassert_equal(kfsw_gpio_ctrl_count(), 3);
	zassert_str_equal(kfsw_gpio_ctrl_name(0), "door");
	zassert_str_equal(kfsw_gpio_ctrl_name(1), "lock");
	zassert_str_equal(kfsw_gpio_ctrl_name(2), "enable");
	zassert_is_null(kfsw_gpio_ctrl_name(3));
	zassert_equal(table->definitions[0].offset, 12);
	zassert_equal(table->definitions[1].offset, 7);
	zassert_equal(table->definitions[2].offset, 18);
	for (size_t i = 0; i < table->count; i++) {
		zassert_false(table->definitions[i].flags & KFSW_PARAM_FLAG_PERSISTENT);
	}
}

ZTEST(gpio_ctrl, test_rejects_bad_names_and_input_writes)
{
	struct kfsw_gpio_ctrl_info info;
	struct kfsw_param_value value = {.type = KFSW_PARAM_U8, .size = 1, .scalar.u8 = 1};

	zassert_equal(kfsw_gpio_ctrl_get("missing", &info), -ENOENT);
	zassert_equal(kfsw_gpio_ctrl_get(NULL, &info), -EINVAL);
	zassert_equal(kfsw_gpio_ctrl_get("door", NULL), -EINVAL);
	zassert_equal(kfsw_gpio_ctrl_set(NULL, true), -EINVAL);
	zassert_equal(kfsw_gpio_ctrl_set("reserved", true), -ENOENT);
	zassert_equal(kfsw_gpio_ctrl_set("door", true), -EACCES);
	zassert_equal(kfsw_param_set("gpio_door", &value), -EACCES);
}

ZTEST(gpio_ctrl, test_inputs_debounce_independently)
{
	struct kfsw_gpio_ctrl_info info;

	zassert_ok(gpio_emul_input_set(door.port, door.pin, 1));
	zassert_ok(gpio_emul_input_set(lock.port, lock.pin, 0));
	k_msleep(40);
	check_value("gpio_door", 0);
	zassert_ok(gpio_emul_input_set(door.port, door.pin, 0));
	zassert_ok(gpio_emul_input_set(lock.port, lock.pin, 1));
	k_msleep(5);
	check_value("gpio_door", 0);
	zassert_ok(gpio_emul_input_set(door.port, door.pin, 1));
	k_msleep(40);
	check_value("gpio_lock", 1);
	zassert_ok(kfsw_gpio_ctrl_get("door", &info));
	zassert_false(info.output);
	zassert_false(info.active);
	zassert_ok(gpio_emul_input_set(door.port, door.pin, 0));
	k_msleep(40);
	check_value("gpio_door", 1);
}

ZTEST(gpio_ctrl, test_write_failure_preserves_raw_and_logical_state)
{
	struct kfsw_param_value value = {.type = KFSW_PARAM_U8, .size = 1, .scalar.u8 = 1};
	struct kfsw_gpio_ctrl_info info;

	zassert_ok(kfsw_gpio_ctrl_set("enable", false));
	zassert_ok(kfsw_gpio_ctrl_init());
	zassert_equal(gpio_emul_output_get_dt(&enable), 1);
	check_value("gpio_enable", 0);
	fail_write = true;
	zassert_equal(kfsw_param_set("gpio_enable", &value), -EIO);
	zassert_equal(kfsw_gpio_ctrl_set("enable", true), -EIO);
	fail_write = false;
	value.scalar.u8 = 2;
	zassert_equal(kfsw_param_set("gpio_enable", &value), -ERANGE);
	zassert_equal(gpio_emul_output_get_dt(&enable), 1);
	check_value("gpio_enable", 0);
	value.scalar.u8 = 1;
	zassert_ok(kfsw_param_set("gpio_enable", &value));
	zassert_equal(gpio_emul_output_get_dt(&enable), 0);
	zassert_ok(kfsw_gpio_ctrl_get("enable", &info));
	zassert_true(info.output);
	zassert_true(info.active);
}

#endif

#if DT_GPIO_PIN(DT_NODELABEL(enable), gpios) == DT_GPIO_PIN(DT_NODELABEL(door), gpios)
ZTEST_SUITE(gpio_ctrl, NULL, NULL, NULL, NULL, NULL);
#else
ZTEST_SUITE(gpio_ctrl, NULL, setup, NULL, NULL, NULL);
#endif
