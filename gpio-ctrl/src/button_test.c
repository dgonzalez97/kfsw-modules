#include <errno.h>

#include <kfsw/modules/gpio_ctrl.h>

#include "button_test_internal.h"
#include "gpio_ctrl_internal.h"

static struct gpio_ctrl_line *button;
static struct gpio_ctrl_line *green;
static struct gpio_ctrl_line *blue;
static struct gpio_ctrl_line *red;

int button_test_bind_lines(void)
{
	button = gpio_ctrl_find("button");
	green = gpio_ctrl_find("green");
	blue = gpio_ctrl_find("blue");
	red = gpio_ctrl_find("red");
	if (button == NULL || green == NULL || blue == NULL || red == NULL) {
		return -ENOENT;
	}
	if (button->input == NULL || green->input != NULL || blue->input != NULL ||
	    red->input != NULL) {
		return -EINVAL;
	}
	return 0;
}

int kfsw_button_test_init(void)
{
	return kfsw_gpio_ctrl_init();
}

int kfsw_button_test_set_led(enum kfsw_button_test_led led, bool on)
{
	return kfsw_button_test_led_gpio_set(led, on);
}

int kfsw_button_test_get_status(struct kfsw_button_test_status *status)
{
	if (status == NULL) {
		return -EINVAL;
	}

	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	if (!gpio_ctrl_ready) {
		k_mutex_unlock(&gpio_ctrl_lock);
		return -EACCES;
	}
	status->press_count = button->input->presses;
	status->last_press_s = button->input->last_press_s;
	status->led_green = green->active;
	status->led_blue = blue->active;
	status->led_red = red->active;
	k_mutex_unlock(&gpio_ctrl_lock);
	return 0;
}

#if CONFIG_ZTEST
void kfsw_button_test_state_reset(bool initially_pressed)
{
	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	button->input->presses = 0;
	button->input->last_press_s = 0;
	button->active = initially_pressed;
	gpio_ctrl_ready = true;
	for (size_t i = 0; i < KFSW_BUTTON_TEST_LED_COUNT; i++) {
		(void)kfsw_button_test_set_led((enum kfsw_button_test_led)i, false);
	}
	k_mutex_unlock(&gpio_ctrl_lock);
}

void kfsw_button_test_process_level(bool pressed, uint64_t monotonic_ms)
{
	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	if (gpio_ctrl_ready) {
		gpio_ctrl_sample(button, pressed, monotonic_ms);
	}
	k_mutex_unlock(&gpio_ctrl_lock);
}

void kfsw_button_test_test_disable(void)
{
	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	gpio_ctrl_ready = false;
	k_mutex_unlock(&gpio_ctrl_lock);
}

void kfsw_button_test_test_set_press_count(uint32_t press_count)
{
	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	button->input->presses = press_count;
	k_mutex_unlock(&gpio_ctrl_lock);
}
#endif
