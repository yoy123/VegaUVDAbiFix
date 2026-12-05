## Combined H.264 + HEVC hardware acceleration — one package

All four hardware operations passed on the same loaded VegaUVDAbiFix 0.2.3 kext on MacPro5,1 / Vega 64 / Sequoia 15.8.3 (24H241):

| Operation | Frames | GPU commands submitted/completed |
| --- | --- | --- |
| H.264 encode | 24/24 | VCELLQ 54/54 |
| H.264 decode | 24/24 | UVDDec 26/26 |
| HEVC encode | 24/24 | UVDEncLLQ 29/29 |
| HEVC decode | 24/24 | UVDDec 26/26 |

Both encoders prohibited software fallback; both decoders returned hardware VideoToolbox frames with zero errors. **One ZIP, one installer, one kext for both codecs.**

The alpha.1 release updates packaging, documentation and validation evidence without changing the tested v0.2.3 kext. It includes the UVD decoder and bounded-clear recovery fixes, HEVC encoding support through UVD, and the VCE firmware-descriptor correction and guarded native H.264 startup.

See [combined test instructions and evidence](docs/combined-codec-validation.md), [technical implementation](docs/vce-encoding-0.2.3.md), and [recovery](docs/recovery.md).

Experimental unsigned kernel extension; exact driver combination only. Long-duration, concurrent, other-build and reset-recovery behavior remain unvalidated. Prepare a tested fallback EFI and full backup. Existing v0.2.3 users need no reinstall for this documentation revision.
