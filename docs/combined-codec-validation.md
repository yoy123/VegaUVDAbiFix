# Combined H.264 and HEVC hardware acceleration

Validated December 5, 2026 on MacPro5,1, Vega 64, macOS Sequoia 15.8.3 (24H241), Monterey-derived AMD X5000 4.0.8, Lilu 1.7.1, loaded VegaUVDAbiFix 0.2.3 UUID 1B109007-65AE-3600-91E8-9D4126646D27. All four tests ran sequentially in one boot. The alpha.1 release is a packaging/documentation revision of the exact same tested kext; no second kext or codec-specific installer is required.

| Codec | Operation | Frames | Queue | Submitted | Completed |
| --- | --- | ---: | --- | ---: | ---: |
| H.264 | Encode | 24 | VCELLQ | 54 | 54 |
| H.264 | Decode | 24 | UVDDec | 26 | 26 |
| HEVC | Encode | 24 | UVDEncLLQ | 29 | 29 |
| HEVC | Decode | 24 | UVDDec | 26 | 26 |

All FFmpeg processes returned 0. Both hardware encoders prohibited software fallback; ffprobe counted 24 frames of the expected codec. Both decoders reported videotoolbox_vld output and 24 frames decoded with zero errors. Positive matched GPU command deltas independently confirm hardware execution. [Machine-readable combined evidence](validation/20261205-023/combined-results.json).

## Reproduce

Use a known-good recovery EFI and stop if any test hangs. After confirming the loaded kext version, run one codec at a time in a fresh directory:

```sh
for codec in h264 hevc; do
  ffmpeg -f lavfi -i testsrc2=size=640x360:rate=24 -frames:v 24 \
    -c:v "${codec}_videotoolbox" -allow_sw 0 -require_sw 0 -b:v 2M "${codec}.mp4" || break
  ffprobe -v error -count_frames -select_streams v:0 \
    -show_entries stream=codec_name,nb_read_frames "${codec}.mp4" || break
  ffmpeg -loglevel verbose -hwaccel videotoolbox -hwaccel_output_format videotoolbox_vld \
    -i "${codec}.mp4" -f null - || break
done
```

Sample IOAccelerator PerformanceStatistics before and after each operation with `ioreg -r -c IOAccelerator -l`. Check the corresponding queue's Commands Submitted and Commands Completed counters. Avoid other video workloads during this test. The command counts may vary; require matching positive deltas rather than a fixed count. See [VCE implementation](vce-encoding-0.2.3.md) and [recovery](recovery.md).

This is short sequential validation, not concurrent, high-resolution, endurance, or reset-recovery validation. Support remains limited to the exact tested driver combination.
