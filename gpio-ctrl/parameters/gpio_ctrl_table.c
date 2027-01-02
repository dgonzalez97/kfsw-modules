#include <errno.h>

#include <kfsw/modules/gpio_ctrl.h>
#include <kfsw/services/parameter.h>

#include "gpio_ctrl_internal.h"

#define MAP_NODE DT_CHOSEN(kfsw_gpio_ctrl)
#define PIN_NODE(node)                                                                             \
	COND_CODE_1(DT_NODE_HAS_PROP(node, source), (DT_PHANDLE(node, source)), (node))
#define IS_INPUT(node) DT_ENUM_HAS_VALUE(node, mode, input)
#define INITIAL(node) DT_ENUM_HAS_VALUE(node, mode, output_active)
#define LINE_NAME(node) DT_NODE_FULL_NAME(node)
#define PARAM_NAME(node) "gpio_" LINE_NAME(node)

BUILD_ASSERT(DT_NODE_HAS_STATUS_OKAY(MAP_NODE) && DT_NODE_HAS_COMPAT(MAP_NODE, kfsw_gpio_ctrl),
	     "kfsw,gpio-ctrl must select an enabled kfsw,gpio-ctrl node");
BUILD_ASSERT(DT_CHILD_NUM_STATUS_OKAY(MAP_NODE) > 0, "Provide at least one named GPIO");

#define CHECK_LINE(node)                                                                           \
	BUILD_ASSERT(DT_NODE_HAS_PROP(node, gpios) != DT_NODE_HAS_PROP(node, source),              \
		     "Supply either gpios or source");                                             \
	BUILD_ASSERT(DT_NODE_HAS_STATUS_OKAY(PIN_NODE(node)) &&                                    \
			     DT_PROP_LEN(PIN_NODE(node), gpios) == 1,                              \
		     "Each line needs one GPIO on an enabled node");                               \
	BUILD_ASSERT(DT_GPIO_PIN(PIN_NODE(node), gpios) < GPIO_MAX_PINS_PER_PORT, "Invalid pin");  \
	BUILD_ASSERT(DT_PROP(node, param_offset) <= KFSW_PARAM_OFFSET_MAX, "Invalid GPIO offset"); \
	BUILD_ASSERT(sizeof(PARAM_NAME(node)) <= KFSW_PARAM_NAME_MAX + 1U, "GPIO name too long");  \
	BUILD_ASSERT(__builtin_strcmp(LINE_NAME(node), "list") != 0, "list is reserved");

DT_FOREACH_CHILD_STATUS_OKAY(MAP_NODE, CHECK_LINE)

/* A repeated PARAM offset must fail the build, before any pin is configured. */
#define OFFSET_ID(node) UTIL_CAT(gpio_param_offset_, DT_PROP(node, param_offset)),
enum { DT_FOREACH_CHILD_STATUS_OKAY(MAP_NODE, OFFSET_ID) };

/* One work item per input. Outputs have no callback or debounce storage. */
#define LINE(node)                                                                                 \
	{.name = LINE_NAME(node),                                                                  \
	 .pin = GPIO_DT_SPEC_GET(PIN_NODE(node), gpios),                                           \
	 .input = COND_CODE_1(IS_INPUT(node), (&(struct gpio_ctrl_input){.line = NULL}), (NULL)),  \
	 .initial = INITIAL(node)},

struct gpio_ctrl_line gpio_ctrl_lines[] = {DT_FOREACH_CHILD_STATUS_OKAY(MAP_NODE, LINE)};
const size_t gpio_ctrl_line_count = ARRAY_SIZE(gpio_ctrl_lines);

static int validate_level(const union kfsw_param_scalar *value)
{
	return value == NULL || value->u8 > 1U ? -ERANGE : 0;
}

static void sample_line(const char *name, void *value)
{
	struct kfsw_gpio_ctrl_info info;
	int result = kfsw_gpio_ctrl_get(name, &info);

	*(uint8_t *)value = result == 0 ? (uint8_t)info.active : UINT8_MAX;
}

/* PARAM callbacks have no context argument. Bind each to its static line name. */
#define APPLY(node)                                                                                \
	static int apply_##node(const union kfsw_param_scalar *value)                              \
	{                                                                                          \
		return kfsw_gpio_ctrl_set(LINE_NAME(node), value->u8 != 0U);                       \
	}

#define CALLBACKS(node)                                                                            \
	static void sample_##node(void *value)                                                     \
	{                                                                                          \
		sample_line(LINE_NAME(node), value);                                               \
	}                                                                                          \
	COND_CODE_1(IS_INPUT(node), (), (APPLY(node)))

DT_FOREACH_CHILD_STATUS_OKAY(MAP_NODE, CALLBACKS)

#define PARAM(node)                                                                                \
	{.name = PARAM_NAME(node),                                                                 \
	 .offset = DT_PROP(node, param_offset),                                                    \
	 .type = KFSW_PARAM_U8,                                                                    \
	 .description = "Logical GPIO level (0 inactive, 1 active, 255 unavailable)",              \
	 .flags = IS_INPUT(node) ? KFSW_PARAM_FLAG_READ_ONLY : 0U,                                 \
	 .default_value.u8 = INITIAL(node),                                                        \
	 .value = &(uint8_t){0},                                                                   \
	 .sample = sample_##node,                                                                  \
	 .validate = IS_INPUT(node) ? NULL : validate_level,                                       \
	 .apply = COND_CODE_1(IS_INPUT(node), (NULL), (apply_##node))},

static const struct kfsw_param_definition gpio_params[] = {
	DT_FOREACH_CHILD_STATUS_OKAY(MAP_NODE, PARAM)};

KFSW_PARAM_TABLE_FITS_THE_LINK(gpio_params);

const struct kfsw_param_definition_set kfsw_gpio_ctrl_param_definitions = {
	.table = KFSW_GPIO_CTRL_PARAM_TABLE_ID,
	.name = "gpio",
	.description = "Named GPIO inputs and outputs from devicetree",
	.definitions = gpio_params,
	.count = ARRAY_SIZE(gpio_params),
};
