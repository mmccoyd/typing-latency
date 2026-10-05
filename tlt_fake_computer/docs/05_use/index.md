# Use

This outlines how the fake is used to collect data
for analyzing the accuracy of the tester.

When capturing data,
start the host capture log before running any test,
or the transfer buffer can fill and log lines can be lost.

## Watch the fake's SWD log, the `defmt` output

To watch the SWD log without reflashing,
assuming the ELF at that path is what was flashed:

```bash
cd tlt_fake_computer
probe-rs attach --chip RP235x \
    target/thumbv8m.main-none-eabihf/release/tlt-fake-computer
```

To also save the log to a file:

```bash
probe-rs attach --chip RP235x \
    --target-output-file fake-defmt.out --log-format "{L} {s}" \
    target/thumbv8m.main-none-eabihf/release/tlt-fake-computer
```

## Watch the tester's CDC

To watch the pass-through CDC data from the tester:

```bash
tio --list
tio -b 115200 /dev/serial/by-id/<the Debug Probe entry>
```

## Graph and log the CDC

Instead of `tio`, you can use the tester's graph utility:

```bash
cd <dir you want logs in>
tlt-graph list
tlt-graph serial <your serial port>
```
