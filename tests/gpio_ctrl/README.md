# Named GPIO unit tests

From an active west environment with native_sim, run

```bash
./k-fsw/tools/ci/unit.sh -p native_sim/native/64 -s kfsw.modules.gpio_ctrl -s kfsw.modules.gpio_ctrl.duplicate
```

The first map uses two independent inputs and an active-low output that
starts active. The second assigns one pin twice and must fail before
configuring it. The older `kfsw.modules.button_test` suites cover the
compatibility API, counter saturation, debounce and release.
