# Vega VCE H.264 encoding — v0.2.3-alpha

## Scope and evidence (December 5, 2026)

MacPro5,1, Vega 64, Sequoia 15.8.3 build 24H241, Monterey-derived AMDRadeonX5000 4.0.8 and Sequoia HWLibs. The loaded kext UUID `1B109007-65AE-3600-91E8-9D4126646D27` matches the packaged x86_64 binary. Its SHA-256 is `514a6270e365d477958e20c0938815000c339a3073baefdf690c72bf4b64b197`.

The earlier 0.2.1 unconditional VCE start guard rejected hardware encoding. v0.2.2 retained that guard while correcting the separate VCE minimum descriptor size. Live traces confirmed a 0x348 descriptor, three cache windows, a present aligned PSP slot 17 firmware address, and 774144 bytes of reserved memory. v0.2.3 permits native initialization only after preflight checks; actual H.264 encoding has now completed successfully.

## Implementation

- UVD comparison at HWLibs 0x29e2b0 remains patched from 0x358 to 0x348; the bounded-clear recovery patch is retained.
- VCE constructor at HWLibs 0x29e695 has a separate minimum-size comparison at 0x29e6f0 (immediate byte 0x29e6f4). Unique 21-byte signature and exact UUID identify the target. The corrected minimum accepts the legacy 0x348 descriptor.
- Protected firmware ID mapping: TTL 13 -> CGS 18 -> PSP 17. The protected firmware window is 392960 bytes; reserved memory windows are 65536 and 708608 bytes at offsets 0 and 65536, totaling 774144 bytes. The firmware window belongs to the protected firmware region and is not added to the reserved allocation.
- AMDVCEHWEngine::start at 0x77dea is routed through an allocation/ownership gate. CailVceInit at 0x23c063 is routed through a second gate validating protected-mode flags, exact windows, nonzero aligned firmware and reserved addresses, and the input base. Native init and its readiness wait are retained. The startup route stays denied until the CAIL route is installed. A hard guard is attempted if startup routing fails.
- Driver UUIDs: AMD X5000 `CA0F82D9-AF3C-3B51-AFEF-BD093CB64A92`, HWLibs `AF4BC84B-8CF5-3635-89AD-891B54E0AE62`. These are binary identifiers, not machine identifiers.

## Reproduce the successful test

After installing and rebooting, confirm the correct loaded version and check boot patch logs. Run one short test first:

```sh
ffmpeg -f lavfi -i testsrc2=size=640x360:rate=24 -frames:v 24 -c:v h264_videotoolbox -allow_sw 0 -require_sw 0 -b:v 2M /tmp/vega-encode.mp4
ffprobe -v error -select_streams v:0 -count_frames -show_entries stream=codec_name,nb_read_frames /tmp/vega-encode.mp4
```

Capture `ioreg -r -c IOAccelerator -l` before and after and inspect `HWChannel VCELLQ | Commands Submitted` and `Commands Completed`. The test returned exit code 0 and ffprobe counted 24 H.264 frames. Both VCELLQ counters increased by 54; the other VCE queue remained zero. [Sanitized machine-readable results](validation/20261205-023/results.json).

For the subsequent same-boot verification of both encoders and both decoders, see [combined codec validation](combined-codec-validation.md).

## Limitations and rollback

The result is a short single-session test on one Mac. No guarantee of 1080p/4K throughput, concurrent sessions, power transitions, reset recovery, or long-duration stability. The exact preflight deliberately restricts support. The gate uses a shared last-init-success flag and private structure offsets, not a fully validated multi-engine lifecycle model. Native initialization may still hang; do not repeatedly trigger a failing test. Prepare an independent bootable EFI and restore the prior verified configuration if needed. v0.2.1/0.2.2 guard behavior intentionally disabled H.264 encoding. The original root-patched drivers remain unmodified on disk.

See [recovery](recovery.md) and [historical diagnosis](h264-encoder.md). No raw machine logs or proprietary driver/firmware files are added to this release.
