# K-FSW Modules

Device and subsystem modules: the code for a specific piece of hardware, built
on the K-FSW services, comms and platform layers.

The examples cover a Holybro SiK UHF radio, named GPIO lines, and an
MCU temperature sensor. The `gpredict` module tracks spacecraft passes.
Add other device or subsystem modules here.

Full documentation is on the [K-FSW site](https://dgonzalez97.github.io/k-fsw/).

## Layers

A module handles one device or subsystem and uses the layers below it:

```text
  kfsw-modules   this repository: a radio, a sensor, a subsystem
       |  uses
       v
  kfsw-services  log, param, files, events, commands, health, update
  kfsw-comms     libcsp and its transports
  kfsw-platform  time, storage, reset cause, watchdog
```

For example, the Holybro radio sends bytes over a transparent serial link, and
the UART, KISS and CSP code stays in `kfsw-comms`.

Select modules at build time with Kconfig and bind their hardware in devicetree.

## Settings

A module defines its own parameter table, and the application registers it when
the module is enabled. The parameter service doesn't depend on any module.

Parameters are addressed by table and offset. Modules use tables 50 to 99;
1 to 24 are core and 25 to 49 are services. Inside its table a module can use
non-overlapping offsets. Table numbers and parameter names must be unique on
the node.

| Table | Module | Values |
| --- | --- | --- |
| 50 | `radio-uhf` | Identity, status, optional encryption settings |
| 51 | `temperature-sensor-example`, as `temp_example` | 7: six readings and a writable alarm threshold |
| 52 | `gpredict` | Pass state, bearings and spacecraft profiles |
| 67 | `gpio-ctrl` compatibility table `button` | Press count, time and three LED controls |
| 68 | `gpio-ctrl`, as `gpio` | One byte per named line |

A duplicate name or address is rejected at startup.

## radio-uhf and Holybro SiK

The API reports the selected implementation and expected hardware and serial
settings. The module does not query the Holybro while it carries traffic;
hardware status is unavailable and the RF link state is `unknown`.

The target devicetree sets the UART and its pins, and `kfsw-comms` handles the
data. The expected baud rate defaults to 57600.

`CONFIG_KFSW_RADIO_UHF_CRYPTO` adds AES-256-GCM on flight and ground. Set
`uhf_key_hex` locally to a random 64-digit hex key; reading it back returns an
empty value. `uhf_encrypt_enable` is the master switch; `uhf_encrypt_tx` and
`uhf_encrypt_rx` select each direction. These settings accept local writes
only, and the radio module saves them outside the FTP directory. Check
`uhf_crypto_error`, then use `comms uhf connect` and `comms uhf status` to inspect sessions.

Packets keep using the current settings while a change is saved. A successful
save applies the change and clears the sessions; a failed save keeps the old
settings. Storage writes do not hold the packet-processing lock.

Authenticated handshakes and packet counters reject replayed data, including
after reset. A replayed handshake can interrupt a session. A node that cannot
read its partner's packets asks for a new session, and a request without an
answer is repeated, both at most once a second. The link then recovers without
an operator; the packets sent meanwhile are lost. Receive decoding
runs outside the interrupt handler; transmit encoding runs in the caller.
The link keeps libcsp's KISS framing and leaves modem settings unchanged.

TX power, network ID and air rate are not writable because the module can't
apply them yet.

SiK AT commands are not supported yet. Entering command mode interrupts the
serial link, so it needs its own design. The module never sends `AT&W`, `AT&F`
or `ATS...` and doesn't change the `MAVLINK=1` setting.

## Named GPIO

[Configure a line and switch LD1](gpio-ctrl/README.md). Each enabled
devicetree child adds a shell name and a PARAM entry. The NUCLEO profile
keeps the original button and LED commands and table 67.

## temperature-sensor-example

The [temperature example](temperature-sensor-example/README.md) publishes readings in a parameter table using the Zephyr sensor API.
On the NUCLEO-L496ZG it reads the factory-calibrated die temperature on ADC1
channel 17; no external wiring is needed.

Reading the ADC takes a driver mutex and sample callbacks run under the table
lock, so the module polls on the shared sensor queue and the table copies the
cached reading. If a read fails, `temp_mcu_mc` is set to a reserved value far outside
any real temperature, `temp_valid` goes to 0 and `temp_failures` increases.

A cached sample older than `KFSW_TEMP_EXAMPLE_MAX_AGE_MS` also reads as invalid.
The failure counter counts failed reads, not age checks.

It measures the die, not the board or the air, and is only accurate to a few
degrees, so use it as a trend.

## gpredict

Choose the delay in [the pass tracking menu](gpredict/Kconfig) with
`CONFIG_KFSW_GPREDICT_GRACE_MS`. The timer starts at the last bearing.
With the five-second default, the module holds after five seconds of
silence and parks after ten. A late poll can go directly to park.

Spacecraft profiles hold pass settings. Enable the parameter and command
services to expose their interfaces. The host supplies the predictor
protocol, the rotator and radio drivers.

From the west workspace root, test the transitions without hardware.

```bash
./k-fsw/tools/ci/unit.sh -s kfsw.modules.gpredict
```

## Module layout

A module can have a public interface, a parameter table, health reporting,
implementations, a shell command and tests. Only create the directories you
need: `radio-uhf` has an interface, a table and a Holybro implementation, but no
health directory.

Every module's Ztest suites live here, in `tests/<suite>/`, and not in k-fsw:
`gpio_ctrl`, `button_test`, `gpredict`, `radio_crypto`, `radio_uhf`, `sensor_queue` and
`temperature_sensor_example`. The k-fsw unit stage runs this directory as a
second Twister suite root.

Sensor modules use the platform's `kfsw_sensor_workqueue_get()` by default.
Select `KFSW_SENSOR_WORKQUEUE` only when the sensor backend is enabled and no
private queue is requested. Offer a module-specific private queue option,
default off, for measured isolation needs. Keep driver calls outside cache
locks; readers copy state and report stale samples without touching hardware.

Module shell commands live in the module behind its own `*_SHELL` Kconfig
option. The application supplies a shared parent command whenever any enabled
child needs it, including `comms` for UHF without CSP.

A shell command file is the one part that does not belong in the module's static
archive. Nothing calls into a shell group; the shell finds it through a linker
section, so a member holding only that section is never pulled in and the
commands are absent from `help` with nothing reporting a problem. Give the file
a Zephyr library instead, which is linked whole:

```cmake
if(CONFIG_KFSW_GPIO_CTRL_SHELL)
    zephyr_library_named(kfsw_gpio_ctrl_shell)
    zephyr_library_sources(src/gpio_ctrl_shell.c)
    zephyr_library_link_libraries(kfsw::gpio_ctrl)
endif()
```

`radio-uhf` needs none of this because its shell code sits in `radio_uhf.c`
next to functions the application calls, which pulls the member in anyway.

## License

Licensed under [Apache 2.0](LICENSE). Third-party dependencies retain their
own licences.
