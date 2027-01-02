#include <errno.h>

#include <zephyr/drivers/gpio/gpio_emul.h>
#include <zephyr/ztest.h>

#include <kfsw/modules/gpio_ctrl.h>
#include <kfsw/services/parameter.h>

static const struct gpio_dt_spec high = GPIO_DT_SPEC_GET(DT_NODELABEL(high), gpios);
static const struct gpio_dt_spec low = GPIO_DT_SPEC_GET(DT_NODELABEL(low), gpios);

#if DT_NODE_HAS_PROP(DT_NODELABEL(gpio0), gpio_reserved_ranges)
ZTEST(gpio_startup, test_reserved_pin_fails_closed)
#elif DT_ENUM_HAS_VALUE(DT_NODELABEL(last), mode, input)
ZTEST(gpio_startup, test_interrupt_error_fails_closed)
#else
ZTEST(gpio_startup, test_output_error_fails_closed)
#endif
{
	const struct kfsw_param_definition_set *const sets[] = {&kfsw_gpio_ctrl_param_definitions};
	struct kfsw_gpio_ctrl_info info;
	struct kfsw_param_value value;

	zassert_ok(kfsw_param_init(sets, ARRAY_SIZE(sets)));
#if DT_NODE_HAS_PROP(DT_NODELABEL(gpio0), gpio_reserved_ranges)
	gpio_flags_t flags;
	zassert_equal(kfsw_gpio_ctrl_init(), -EINVAL);
	zassert_ok(gpio_emul_flags_get_dt(&high, &flags));
	zassert_equal(flags & GPIO_OUTPUT, 0);
	zassert_ok(gpio_emul_flags_get_dt(&low, &flags));
	zassert_equal(flags & GPIO_OUTPUT, 0);
#else
	zassert_equal(kfsw_gpio_ctrl_init(), -ENOTSUP);
	zassert_equal(kfsw_gpio_ctrl_init(), -ENOTSUP);
	zassert_equal(gpio_emul_output_get_dt(&high), 0);
	zassert_equal(gpio_emul_output_get_dt(&low), 1);
#endif
	zassert_equal(kfsw_gpio_ctrl_set("high", true), -EACCES);
	zassert_equal(kfsw_gpio_ctrl_get("low", &info), -EACCES);
	zassert_ok(kfsw_param_get("gpio_high", &value));
	zassert_equal(value.scalar.u8, UINT8_MAX);
}

ZTEST_SUITE(gpio_startup, NULL, NULL, NULL, NULL, NULL);
