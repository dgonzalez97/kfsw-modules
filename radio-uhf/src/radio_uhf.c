#include <errno.h>

#if CONFIG_KFSW_RADIO_UHF_SHELL
#include <zephyr/shell/shell.h>
#endif
#include <zephyr/sys/util.h>

#include <kfsw/modules/radio_uhf.h>

#include "radio_uhf_internal.h"

#if CONFIG_KFSW_RADIO_UHF_HOLYBRO
#define KFSW_RADIO_UHF_SELECTED_IMPLEMENTATION kfsw_radio_uhf_holybro
#else
#error "No K-FSW UHF radio implementation selected"
#endif

int kfsw_radio_uhf_get_info(struct kfsw_radio_uhf_info *info)
{
	const struct kfsw_radio_uhf_implementation *implementation =
		&KFSW_RADIO_UHF_SELECTED_IMPLEMENTATION;

	if (info == NULL) {
		return -EINVAL;
	}

	*info = (struct kfsw_radio_uhf_info){
		.implementation = implementation->name,
		.expected_hardware = implementation->expected_hardware,
		.expected_serial_baud = implementation->expected_serial_baud,
		.expected_hardware_flow_control = implementation->expected_hardware_flow_control,
		.hardware_status_available = false,
		.link_state = KFSW_RADIO_UHF_LINK_UNKNOWN,
	};
	return 0;
}

const char *kfsw_radio_uhf_link_state_name(enum kfsw_radio_uhf_link_state state)
{
	switch (state) {
	case KFSW_RADIO_UHF_LINK_UNKNOWN:
	default:
		return "unknown";
	}
}

#if CONFIG_KFSW_RADIO_UHF_SHELL
static int cmd_uhf_status(const struct shell *sh, size_t argc, char **argv)
{
	struct kfsw_radio_uhf_info info;
	int result;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	result = kfsw_radio_uhf_get_info(&info);
	if (result != 0) {
		shell_error(sh, "UHF status unavailable (%d)", result);
		return result;
	}

	shell_print(sh, "UHF radio");
	shell_print(sh, "enabled: yes");
	shell_print(sh, "implementation: %s", info.implementation);
	shell_print(sh, "expected hardware: %s", info.expected_hardware);
	shell_print(sh, "configuration source: build-time expectation, not hardware readback");
	shell_print(sh, "expected serial: %u 8N1", info.expected_serial_baud);
	shell_print(sh, "expected flow control: %s",
		    info.expected_hardware_flow_control ? "hardware" : "none");
	shell_print(sh, "hardware status: %s",
		    info.hardware_status_available ? "available" : "unavailable");
	shell_print(sh, "RF link: %s", kfsw_radio_uhf_link_state_name(info.link_state));

#if CONFIG_KFSW_RADIO_UHF_CRYPTO
	struct kfsw_radio_crypto_info crypto;
	kfsw_radio_uhf_crypto_get(&crypto);
	shell_print(sh, "protection: %s, TX %s, RX %s", crypto.enabled ? "enabled" : "disabled",
		    crypto.encrypt_tx ? "encrypted" : "plain",
		    crypto.encrypt_rx ? "required" : "plain");
	shell_print(sh, "key: %s, sessions TX/RX: %u/%u, last error: %d",
		    crypto.key_set ? "set" : "missing", crypto.tx_ready, crypto.rx_ready,
		    crypto.last_error);
	shell_print(sh, "authenticated: %u, rejected: %u, replays: %u", crypto.authenticated,
		    crypto.rejected, crypto.replays);
#endif

	return 0;
}

#if CONFIG_KFSW_RADIO_UHF_CRYPTO
static int cmd_uhf_connect(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);
	int result = kfsw_radio_uhf_crypto_connect();
	shell_print(sh, "Radio session request: %d", result);
	return result;
}
#endif

SHELL_STATIC_SUBCMD_SET_CREATE(uhf_commands,
#if CONFIG_KFSW_RADIO_UHF_CRYPTO
    SHELL_CMD_ARG(connect, NULL, "Establish radio sessions with the configured partner node.", cmd_uhf_connect, 1, 0),
#endif
	SHELL_CMD_ARG(status, NULL, "Show configured UHF radio identity and status.",
		      cmd_uhf_status, 1, 0),
	SHELL_SUBCMD_SET_END);

/* Under the composition's comms group, next to the other links. */
SHELL_SUBCMD_ADD((comms), uhf, &uhf_commands, "UHF radio diagnostics.", NULL, 1, 0);
#endif
