# Named GPIO

## Turn on the NUCLEO-L496ZG green LED

Build the opt-in profile from the west root.

```bash
./k-fsw/tools/build.sh nucleo_l496zg --profile nucleo-button-test
```

On a board running that profile, use the K-FSW shell.

```text
gpio list
gpio green on
param get gpio_green
gpio green off
gpio button
```

LD1 lights on `on`. The parameter reads `1`. You can also write
`param set gpio_green 0` to turn LD1 off. The profile maps USER, LD1, LD2
and LD3 to `button`, `green`, `blue` and `red` at offsets 0–3.

## Define a line

Enable `CONFIG_GPIO`, `CONFIG_KFSW_PARAM`, `CONFIG_KFSW_GPIO_CTRL` and
`CONFIG_KFSW_GPIO_CTRL_SHELL` in a shell profile. Leave Zephyr's
`CONFIG_GPIO_SHELL` off. For just LD1, leave `CONFIG_KFSW_BUTTON_TEST` off
and use this overlay.

```dts
/ {
    chosen { kfsw,gpio-ctrl = &lines; };
    lines: gpio-lines {
        compatible = "kfsw,gpio-ctrl";
        green {
            source = <&green_led_1>;
            mode = "output-inactive";
            param-offset = <1>;
        };
    };
};
```

Each enabled child adds `gpio <name> [on|off|1|0]` and a unitless
`gpio_<name>` byte in table 68. Use up to 35 lines with names of at most
27 characters. Keep each offset (0–255) unique and stable. Use `source`
for a board node or replace it with a single
`gpios = <&gpioc 7 GPIO_ACTIVE_HIGH>;` for direct wiring. Give each pin
one owner. The name `list` is reserved.

- `input` is read-only. Edges restart `CONFIG_KFSW_GPIO_CTRL_DEBOUNCE_MS`
  (30 ms by default). After a read error PARAM reports 255. One retry
  follows after 100 ms. If that fails, the value stays unavailable until
  the next edge restarts debounce.
- `output-inactive` and `output-active` set the logical startup level.
  Active-low wiring inverts the pin. Reads report the last successful
  setting. Shell and PARAM writes (local or remote) apply immediately
  without a PIN. Nothing is saved across resets. A startup error disables
  all lines until reset. The driver tries to deactivate outputs it touched.
  An `output-active` pin can turn on briefly before a later step fails.

The NUCLEO profile keeps `button_test status`, `test led green on` and
table 67, including `led_green` and the other former names. For a sampled
sensor and a persistent threshold, see the
[temperature example](../temperature-sensor-example/README.md).
