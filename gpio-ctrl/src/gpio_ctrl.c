#include <errno.h>
#include <string.h>

#include <kfsw/modules/gpio_ctrl.h>

#include "gpio_ctrl_internal.h"

K_MUTEX_DEFINE(gpio_ctrl_lock);
bool gpio_ctrl_ready;

size_t kfsw_gpio_ctrl_count(void)
{
	return gpio_ctrl_line_count;
}

const char *kfsw_gpio_ctrl_name(size_t index)
{
	return index < gpio_ctrl_line_count ? gpio_ctrl_lines[index].name : NULL;
}

struct gpio_ctrl_line *gpio_ctrl_find(const char *name)
{
	for (size_t i = 0; i < gpio_ctrl_line_count; i++) {
		if (strcmp(gpio_ctrl_lines[i].name, name) == 0) {
			return &gpio_ctrl_lines[i];
		}
	}
	return NULL;
}

int kfsw_gpio_ctrl_get(const char *name, struct kfsw_gpio_ctrl_info *info)
{
	if (name == NULL || info == NULL) {
		return -EINVAL;
	}

	const struct gpio_ctrl_line *line = gpio_ctrl_find(name);
	if (line == NULL) {
		return -ENOENT;
	}

	int result = 0;
	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	if (!gpio_ctrl_ready) {
		result = -EACCES;
	} else if (line->input != NULL && line->input->error != 0) {
		result = line->input->error;
	} else {
		info->name = line->name;
		info->output = line->input == NULL;
		info->active = line->active;
	}
	k_mutex_unlock(&gpio_ctrl_lock);
	return result;
}

int kfsw_gpio_ctrl_set(const char *name, bool active)
{
	if (name == NULL) {
		return -EINVAL;
	}
	struct gpio_ctrl_line *line = gpio_ctrl_find(name);
	if (line == NULL) {
		return -ENOENT;
	}
	if (line->input != NULL) {
		return -EACCES;
	}

	int result = 0;
	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	if (!gpio_ctrl_ready) {
		result = -EACCES;
	} else {
		result = gpio_ctrl_drive(&line->pin, active);
		if (result == 0) {
			line->active = active;
		}
	}
	k_mutex_unlock(&gpio_ctrl_lock);
	return result;
}

void gpio_ctrl_sample(struct gpio_ctrl_line *line, bool active, uint64_t now_ms)
{
	struct gpio_ctrl_input *input = line->input;

	input->error = 0;
	if (active && !line->active) {
		if (input->presses < UINT32_MAX) {
			input->presses++;
		}
		input->last_press_s = (uint32_t)MIN(now_ms / 1000U, UINT32_MAX);
	}
	line->active = active;
}

int kfsw_gpio_ctrl_init(void)
{
	static int result;
	static bool attempted;

	k_mutex_lock(&gpio_ctrl_lock, K_FOREVER);
	/* Never reinitialize work items while an earlier callback might still run. */
	if (!attempted) {
		attempted = true;
#if CONFIG_KFSW_BUTTON_TEST
		result = button_test_bind_lines();
#endif
		if (result == 0) {
			result = gpio_ctrl_prepare();
		}
		gpio_ctrl_ready = result == 0;
	}
	k_mutex_unlock(&gpio_ctrl_lock);
	return result;
}
