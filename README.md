# VegaUVDAbiFix

**v0.2.3-alpha.1 — Combined H.264 and HEVC hardware encoding and decoding verified on Vega 64 / Sequoia.** Experimental OpenCore/Lilu plugin for the Monterey-derived AMD driver stack used by OCLP on Intel Macs. This release preserves the UVD decoder correction and bounded-clear recovery patch, fixes a separate VCE firmware descriptor mismatch, and replaces the unconditional VCE crash guard with conditional native startup checks.

[Download v0.2.3-alpha.1](https://github.com/yoy123/VegaUVDAbiFix/releases/tag/v0.2.3-alpha.1) | [Technical implementation and validation](docs/vce-encoding-0.2.3.md) | [Recovery](docs/recovery.md)

## Results on tested system

Mac Pro 5,1 (dual X5690, no AVX2), Radeon RX Vega 64 8 GB, macOS Sequoia 15.8.3 (24H241), Monterey AMD driver 4.0.8, Lilu 1.7.1. The exact tested v0.2.3 binary is included.

| Operation | Frames | GPU queue commands submitted/completed |
| --- | --- | --- |
| H.264 hardware encoding | 24/24 | VCELLQ 54/54 |
| H.264 hardware decoding | 24/24 | UVDDec 26/26 |
| HEVC hardware encoding | 24/24 | UVDEncLLQ 29/29 |
| HEVC hardware decoding | 24/24 | UVDDec 26/26 |

All four operations passed sequentially on the same boot and exact v0.2.3 kext, with software encoder fallback disabled, hardware decode output format confirmed, and matching GPU command counts. **One installer, one kext, both codecs.** The alpha.1 suffix is a documentation/packaging revision; the kext is unchanged from v0.2.3. [Combined test evidence and instructions](docs/combined-codec-validation.md). Long-duration encoding, sleep/wake, concurrent sessions, GPU reset recovery, and other GPUs/builds remain unvalidated.

## What it patches

- UVD: firmware descriptor comparison 0x358 to 0x348; bounded firmware clear retained.
- VCE: separate minimum descriptor size 0x358 to 0x348, restoring cache-window and firmware allocation calculations.
- VCE startup: verifies allocation, ownership and protected firmware/cache-window prerequisites before admitting native driver startup and CAIL initialization. Native return codes and readiness checks are preserved. No forced success or firmware files are bundled.

The patch operates in kernel memory, not on Apple system binaries. Exact target signatures and UUIDs restrict the experimental driver paths. See [technical notes](docs/vce-encoding-0.2.3.md).

## Requirements

- Intel macOS Sequoia 15.x (Darwin 24) running OpenCore and an already-functional Lilu installation.
- Supported Vega UVD7 hardware plus OCLP's Monterey-derived AMD graphics driver with the **exact** expected kernel binary signature.
- An already-correct AppleGVA-capable SMBIOS/board-id: the plugin does not repair board-id capability gating.
- A working alternative OpenCore USB/EFI and a complete EFI backup for recovery.
- The installer is tested only against build 24H241 / Vega 64. Different macOS 15 builds or Vega GPUs require an explicit --allow-untested flag and remain unvalidated.
- No support for Apple Silicon or macOS outside Sequoia. Binary is unsigned; security policy must already permit OpenCore injection.

## Installation

1. Make an **independent, full EFI backup** and prepare a known-good recovery USB before changing boot files.
2. In Terminal, run **diskutil list** and identify the actual EFI partition used by your OpenCore. Do not assume it is disk0s1.
3. Download and extract the [v0.2.3-alpha.1 release archive](https://github.com/yoy123/VegaUVDAbiFix/releases/tag/v0.2.3-alpha.1).
4. From the extracted release directory, run (replace disk0s1 with your own EFI identifier):

        sudo ./install.sh --efi disk0s1

5. Type INSTALL when prompted. The installer validates the Mac, GPU, AMD binary signature, Lilu, package and OpenCore configuration; backs up the entire existing EFI/OC folder to the user's home directory; injects one Kernel/Add entry immediately after Lilu; verifies the result; and unmounts the selected EFI if it mounted it.
6. **Reboot manually only after you are ready.** The installer never reboots.

Backups go to ~/VegaUVDAbiFix-backups by default, or to a custom --backup-dir. Avoid storing your only backup on the same drive. For untested Sequoia build/GPU combinations, use --allow-untested only after understanding the risks; the exact driver UUID and signature checks are always mandatory.

### Upgrading from a previous release

Make a full EFI backup first. For an installation made by the standard installer, uninstall the old version before installing this release; do not reboot between removal and installation. For a manually versioned bundle path, use the existing entry as a guide and ensure exactly one VegaUVDAbiFix entry is enabled after Lilu. The installer deliberately refuses duplicate entries, including versioned names. See [recovery](docs/recovery.md).

### Verify

        sudo ./status.sh --efi disk0s1
        kmutil showloaded | grep VegaUVDAbiFix
        sudo dmesg | grep -i vegauvd

Immediately after boot, look for the VCE ABI patch and both startup gates being enabled. Kernel log messages may rotate out of dmesg. Test actual H.264 encoding with software fallback disabled:

        ffmpeg -f lavfi -i testsrc2=size=640x360:rate=24 -frames:v 24 -c:v h264_videotoolbox -allow_sw 0 -b:v 2M /tmp/vega-encode.mp4
        ffprobe -v error -count_frames -select_streams v:0 -show_entries stream=codec_name,nb_read_frames /tmp/vega-encode.mp4

Check for 24 H.264 frames and positive, matching VCELLQ submitted/completed deltas in IOAccelerator PerformanceStatistics. See [validation and limitations](docs/vce-encoding-0.2.3.md).

Hardware support being advertised does not prove the GPU decoded video. Run a hardware-required session test (see [Swift example](tests/vt_decode.swift)) and/or:

        ffmpeg -f lavfi -i "testsrc2=size=640x360:rate=24" -t 1 -c:v libx264 -y /tmp/vega-h264.mp4
        ffmpeg -hwaccel videotoolbox -hwaccel_output_format videotoolbox_vld -i /tmp/vega-h264.mp4 -f null -

Check that the reported decoded pixel format is videotoolbox_vld; FFmpeg can fall back to software if not properly constrained.

## Uninstallation

        sudo ./uninstall.sh --efi disk0s1

Removes only this plugin's Kernel/Add entry and EFI kext directory. Takes another complete OpenCore backup first. Reboot manually. [Recovery and troubleshooting](docs/recovery.md).

## Build from source

The BSD-derived kernel source and Xcode project are under [CPUFriend](CPUFriend/). Original CPUFriend filenames were retained to preserve scaffold provenance, but the resulting kext identifies as org.dan.gpu.VegaUVDAbiFix.

With Xcode, git, curl and internet access:

        ./scripts/build.sh

Build helper fetches official MacKernelSDK and Lilu 1.7.1 DEBUG headers/libraries, compiles a new binary into DerivedData/Build/Products/Debug, and does **not** install it. The downloadable alpha archive instead bundles the binary tested on the Mac. Independently built binaries must be revalidated before use.

Unit tests run on macOS or Linux:

        python3 -m unittest discover -s tests -v

## License and credit

Based on the CPUFriend scaffold by PMheart; the original [BSD 3-Clause license](LICENSE) and copyright attribution are retained. [Lilu](https://github.com/acidanthera/Lilu), [MacKernelSDK](https://github.com/acidanthera/MacKernelSDK), and [OCLP](https://github.com/dortania/OpenCore-Legacy-Patcher) are separate upstream projects and are not bundled. No Apple kernel binary, GPU driver, firmware, or other proprietary system software is shipped.

**Warning:** This is an experimental unsigned kernel patch on unsupported macOS hardware. It may cause kernel panics, boot failures, incompatibilities after updates, or data loss. You must have a tested rollback route. No diagnostics are uploaded by this project.
