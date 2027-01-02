#ifndef KFSW_MODULES_BUTTON_TEST_INTERNAL_H
#define KFSW_MODULES_BUTTON_TEST_INTERNAL_H

#include <kfsw/modules/button_test.h>

int kfsw_button_test_led_gpio_set(enum kfsw_button_test_led led, bool on);

#if CONFIG_ZTEST
void kfsw_button_test_state_reset(bool initially_pressed);
void kfsw_button_test_process_level(bool pressed, uint64_t monotonic_ms);
void kfsw_button_test_test_disable(void);
void kfsw_button_test_test_set_press_count(uint32_t press_count);
#endif

#endif
