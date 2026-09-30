# Use

When capturing data,
start the host capture log before running any test,
or the transfer buffer can fill and log lines be lost.

## Watch the fake's `defmt` log

To watch the log without reflashing,
assuming the board has the ELF at the supplied path:

```bash
cd tlt_fake_computer
probe-rs attach --chip RP2040 \
    target/thumbv6m-none-eabi/release/tlt_fake_computer
```

To also capture it to a logfile:

```bash
probe-rs attach --chip RP2040 \
    --target-output-file fake-defmt.out --log-format "{L} {s}" \
    target/thumbv6m-none-eabi/release/tlt_fake_computer
```

## Watch the tester's CDC

To watch the passthrough CDC data from the tester:

```bash
tio --list
tio -b 115200 /dev/serial/by-id/<the Debug Probe entry>
```

## To graph and log the CDC

Instead of `tio` you can use the tester's graph utility:

```bash
cd <dir you want logs in>
tlt-graph list
tlt-graph serial <your serial port>
```
