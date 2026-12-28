---

## Flashing

Download the `.uf2` named for your board, hold `BOOTSEL` while plugging the
board in, and drag the file onto the drive that appears. Full steps:
<https://typing-latency.readthedocs.io/en/latest/02_build/firmware.html>

## Verifying

`SHA256SUMS` covers the firmware files and debug symbols attached here:

```bash
sha256sum -c --ignore-missing SHA256SUMS
```

`--ignore-missing` skips the boards you didn't download; without it they're
reported as failures beside the one that passed.

For the signed tag and build provenance checks, and what each one does and
doesn't show:
<https://typing-latency.readthedocs.io/en/latest/02_build/verify.html>
