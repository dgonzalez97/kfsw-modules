# Input read failures

From an active west environment run
`./k-fsw/tools/ci/unit.sh -s kfsw.modules.gpio_ctrl.input_fault`.
The native test driver can deliver another edge during a read or fail reads
of a held signal. The tests inspect the public API and PARAM without touching
any physical pins.
