#include <errno.h>

#include <kfsw/modules/gpio_ctrl.h>

#include "button_test_internal.h"
#include "gpio_ctrl_internal.h"

/* Older compositions select individual chosen nodes or run without GPIO. */
#if !CONFIG_KFSW_GPIO_CTRL
static struct gpio_ctrl_input button_input;

struct gpio_ctrl_line gpio_ctrl_lines[] = {
	{
		.name = "button",
		.input = &button_input,
#if CONFIG_KFSW_BUTTON_TEST_GPIO
		.pin = GPIO_DT_SPEC_GET(DT_CHOSEN(kfsw_button_test_button), gpios),
#endif
	},
#if CONFIG_KFSW_BUTTON_TEST_LED_GPIO
	{.name = "green", .pin = GPIO_DT_SPEC_GET(DT_CHOSEN(kfsw_button_test_led_green), gpios)},
	{.name = "blue", .pin = GPIO_DT_SPEC_GET(DT_CHOSEN(kfsw_button_test_led_blue), gpios)},
	{.name = "red", .pin = GPIO_DT_SPEC_GET(DT_CHOSEN(kfsw_button_test_led_red), gpios)},
#else
	{.name = "green"},
	{.name = "blue"},
	{.name = "red"},
#endif
};
const size_t gpio_ctrl_line_count = ARRAY_SIZE(gpio_ctrl_lines);
#endif

int kfsw_button_test_led_gpio_set(enum kfsw_button_test_led led, bool on)
{
	static const char *const names[] = {"green", "blue", "red"};

	if ((unsigned int)led >= ARRAY_SIZE(names)) {
		return -EINVAL;
	}
	return kfsw_gpio_ctrl_set(names[led], on);
}
