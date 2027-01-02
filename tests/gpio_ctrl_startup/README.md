# GPIO startup failures

Run `./k-fsw/tools/ci/unit.sh -s kfsw.modules.gpio_ctrl.interrupt_error`
from the active west workspace. The emulator rejects a required interrupt.
The `output_error` and `reserved_pin` variants check an unsupported output
mode and an unavailable controller pin. Each boots with a fresh map.
