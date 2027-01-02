#ifndef KFSW_GPIO_CTRL_INTERNAL_H
#define KFSW_GPIO_CTRL_INTERNAL_H

#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>

struct gpio_ctrl_input {
	struct gpio_callback callback;
	struct k_work_delayable work;
	struct gpio_ctrl_line *line;
	atomic_t edges;
	atomic_val_t retried_edge;
	int error;
	uint32_t presses;
	uint32_t last_press_s;
};

struct gpio_ctrl_line {
	const char *name;
	struct gpio_dt_spec pin;
	struct gpio_ctrl_input *input;
	bool initial;
	bool active;
};

extern struct gpio_ctrl_line gpio_ctrl_lines[];
extern const size_t gpio_ctrl_line_count;

/* The compatibility snapshot needs the same lock as input and output updates. */
extern struct k_mutex gpio_ctrl_lock;
extern bool gpio_ctrl_ready;
int gpio_ctrl_prepare(void);
int gpio_ctrl_drive(const struct gpio_dt_spec *pin, bool active);
struct gpio_ctrl_line *gpio_ctrl_find(const char *name);
void gpio_ctrl_sample(struct gpio_ctrl_line *line, bool active, uint64_t now_ms);

#if CONFIG_KFSW_BUTTON_TEST
int button_test_bind_lines(void);
#endif

#endif
