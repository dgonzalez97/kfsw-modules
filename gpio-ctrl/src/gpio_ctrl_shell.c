#include <errno.h>
#include <string.h>

#include <zephyr/shell/shell.h>

#include <kfsw/modules/gpio_ctrl.h>

static int show_line(const struct shell *sh, const char *name)
{
	struct kfsw_gpio_ctrl_info info;
	int result = kfsw_gpio_ctrl_get(name, &info);

	if (result != 0) {
		shell_error(sh, "%s: unavailable (%d)", name, result);
		return result;
	}
	shell_print(sh, "%s %s %u", info.name, info.output ? "output" : "input",
		    (unsigned int)info.active);
	return 0;
}

static int cmd_gpio(const struct shell *sh, size_t argc, char **argv)
{
	const char *name = argv[1];

	if (argc == 2 && strcmp(name, "list") == 0) {
		int result = 0;
		for (size_t i = 0; i < kfsw_gpio_ctrl_count(); i++) {
			int rc = show_line(sh, kfsw_gpio_ctrl_name(i));
			if (rc != 0) {
				result = rc;
			}
		}
		return result;
	}
	if (argc == 3) {
		bool active = strcmp(argv[2], "on") == 0 || strcmp(argv[2], "1") == 0;
		if (!active && strcmp(argv[2], "off") != 0 && strcmp(argv[2], "0") != 0) {
			shell_error(sh, "Expected on, off, 1 or 0");
			return -EINVAL;
		}
		int result = kfsw_gpio_ctrl_set(name, active);
		if (result != 0) {
			shell_error(sh, "%s: write refused (%d)", name, result);
			return result;
		}
	}
	return show_line(sh, name);
}

SHELL_CMD_ARG_REGISTER(gpio, NULL, "gpio list | gpio <name> [on|off|1|0]", cmd_gpio, 2, 1);
