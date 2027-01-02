#include <errno.h>

#include <kfsw/platform/time.h>

#include "gpio_ctrl_internal.h"

int gpio_ctrl_drive(const struct gpio_dt_spec *pin, bool active)
{
#if CONFIG_GPIO
	if (pin->port != NULL) {
		return gpio_pin_set_dt(pin, active);
	}
#endif
	/* The original software-only test has no physical pins. */
	return 0;
}

#if CONFIG_KFSW_GPIO_CTRL || CONFIG_KFSW_BUTTON_TEST_GPIO
#if CONFIG_KFSW_GPIO_CTRL
#define DEBOUNCE_MS CONFIG_KFSW_GPIO_CTRL_DEBOUNCE_MS
#else
#define DEBOUNCE_MS CONFIG_KFSW_BUTTON_TEST_DEBOUNCE_MS
#endif

static void debounce(struct k_work *work)
{
	struct gpio_ctrl_input *input =
		CONTAINER_OF(k_work_delayable_from_work(work), struct gpio_ctrl_input, work);

	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	if (gpio_ctrl_ready && k_work_delayable_remaining_get(&input->work) == 0) {
		int level = gpio_pin_get_dt(&input->line->pin);
		if (level < 0) {
			input->error = level;
		} else {
			gpio_ctrl_sample(input->line, level != 0, kfsw_time_monotonic_ms());
		}
	}
	k_mutex_unlock(&gpio_ctrl_lock);
}

static void edge(const struct device *port, struct gpio_callback *callback, gpio_port_pins_t pins)
{
	struct gpio_ctrl_input *input = CONTAINER_OF(callback, struct gpio_ctrl_input, callback);

	ARG_UNUSED(port);
	ARG_UNUSED(pins);
	(void)k_work_reschedule(&input->work, K_MSEC(DEBOUNCE_MS));
}

static int start_input(struct gpio_ctrl_line *line)
{
	struct gpio_ctrl_input *input = line->input;
	int result = gpio_pin_configure_dt(&line->pin, GPIO_INPUT);

	if (result != 0) {
		return result;
	}
	int level = gpio_pin_get_dt(&line->pin);
	if (level < 0) {
		return level;
	}
	/* A line already active at boot is not a new press. */
	line->active = level != 0;
	input->line = line;
	k_work_init_delayable(&input->work, debounce);
	gpio_init_callback(&input->callback, edge, BIT(line->pin.pin));
	result = gpio_add_callback(line->pin.port, &input->callback);
	if (result != 0) {
		return result;
	}
	result = gpio_pin_interrupt_configure_dt(&line->pin, GPIO_INT_EDGE_BOTH);
	if (result != 0) {
		(void)gpio_remove_callback(line->pin.port, &input->callback);
		return result;
	}
	/* Reconcile a transition between the first sample and interrupt enable. */
	(void)k_work_reschedule(&input->work, K_MSEC(DEBOUNCE_MS));
	return 0;
}

static int start_inputs(void)
{
	for (size_t i = 0; i < gpio_ctrl_line_count; i++) {
		struct gpio_ctrl_line *line = &gpio_ctrl_lines[i];
		if (line->input == NULL) {
			continue;
		}
		int result = start_input(line);
		if (result == 0) {
			continue;
		}
		for (size_t j = 0; j < i; j++) {
			struct gpio_ctrl_line *prior = &gpio_ctrl_lines[j];
			if (prior->input != NULL) {
				(void)gpio_pin_interrupt_configure_dt(&prior->pin,
								      GPIO_INT_DISABLE);
				(void)gpio_remove_callback(prior->pin.port,
							   &prior->input->callback);
				(void)k_work_cancel_delayable(&prior->input->work);
			}
		}
		return result;
	}
	return 0;
}
#endif

int gpio_ctrl_prepare(void)
{
#if CONFIG_GPIO
	for (size_t i = 0; i < gpio_ctrl_line_count; i++) {
		const struct gpio_ctrl_line *line = &gpio_ctrl_lines[i];
		if (line->pin.port == NULL) {
			continue;
		}
		if (!gpio_is_ready_dt(&line->pin)) {
			return -ENODEV;
		}
		for (size_t j = 0; j < i; j++) {
			const struct gpio_dt_spec *other = &gpio_ctrl_lines[j].pin;
			if (line->pin.port == other->port && line->pin.pin == other->pin) {
				return -EADDRINUSE;
			}
		}
	}
	for (size_t i = 0; i < gpio_ctrl_line_count; i++) {
		struct gpio_ctrl_line *line = &gpio_ctrl_lines[i];
		if (line->input != NULL || line->pin.port == NULL) {
			continue;
		}
		gpio_flags_t flags = line->initial ? GPIO_OUTPUT_ACTIVE : GPIO_OUTPUT_INACTIVE;
		int rc = gpio_pin_configure_dt(&line->pin, flags);
		if (rc != 0) {
			return rc;
		}
		line->active = line->initial;
	}
#endif
#if CONFIG_KFSW_GPIO_CTRL || CONFIG_KFSW_BUTTON_TEST_GPIO
	return start_inputs();
#else
	return 0;
#endif
}
