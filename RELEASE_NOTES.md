## H.264 hardware encoding restored — experimental alpha

On MacPro5,1 / Vega 64 / Sequoia 15.8.3 (24H241), v0.2.3 encoded 24/24 H.264 frames using VideoToolbox with software fallback disabled. The VCELLQ GPU counters recorded 54 submitted and 54 completed commands. FFmpeg exited successfully and ffprobe independently counted 24 H.264 frames.

- Corrects the separate VCE firmware-context descriptor minimum from 0x358 to 0x348.
- Replaces the unconditional VCE startup guard with allocation, ownership and protected-firmware preflight gates that preserve native initialization and error returns.
- Preserves the existing UVD decoding and bounded-clear recovery patches.
- Includes the exact tested x86_64 kext, source, installer, validation evidence and recovery instructions.

**Compatibility:** validated on the exact Monterey AMD X5000 / Sequoia HWLibs binary combination. Other builds and GPUs are not validated. Long-duration encoding, concurrent sessions and GPU reset stability are not established. This is an unsigned experimental kernel extension; prepare a tested fallback EFI and a complete backup before installation.

See [implementation and verification](docs/vce-encoding-0.2.3.md), [recovery](docs/recovery.md), and the README for installation. Existing installations must avoid duplicate plugin entries.
