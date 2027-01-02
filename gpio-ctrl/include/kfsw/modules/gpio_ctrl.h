#ifndef KFSW_MODULES_GPIO_CTRL_H
#define KFSW_MODULES_GPIO_CTRL_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @defgroup kfsw_modules_gpio_ctrl Named GPIO lines
 *  @ingroup kfsw_modules
 *  Logical levels include the polarity specified in devicetree.
 *  @{
 */

/** Live, volatile GPIO parameters in the module band. */
#define KFSW_GPIO_CTRL_PARAM_TABLE_ID 68U
/** One @c gpio_ parameter per enabled line. */
extern const struct kfsw_param_definition_set kfsw_gpio_ctrl_param_definitions;

/** A cached logical level and the line's fixed direction. */
struct kfsw_gpio_ctrl_info {
	const char *name; /**< Static devicetree name. */
	bool output;      /**< Only outputs accept writes. */
	bool active;      /**< Debounced input or last successful output setting. */
};

/** Configure the map once. Returns zero or a negative configuration or driver error.
 * On failure, writes stay disabled and cleanup of attempted outputs is best effort. */
int kfsw_gpio_ctrl_init(void);

/** Number of enabled lines. */
size_t kfsw_gpio_ctrl_count(void);

/** Look up the static name by list position. Returns NULL beyond the end. */
const char *kfsw_gpio_ctrl_name(size_t index);

/** Read a line. Returns -ENOENT for an unknown name or -EACCES before startup. */
int kfsw_gpio_ctrl_get(const char *name, struct kfsw_gpio_ctrl_info *info);

/** Set an output immediately. Returns -EACCES for inputs or a negative driver error. */
int kfsw_gpio_ctrl_set(const char *name, bool active);

/** @} */
#ifdef __cplusplus
}
#endif

#endif
