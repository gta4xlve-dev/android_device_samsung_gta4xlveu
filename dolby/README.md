# SM-P613 Dolby Codec2 decoding

The optional vendor service exposes `c2.dolby.eac3.decoder` for AC-3,
E-AC-3 and E-AC-3 JOC through the separate HIDL Codec2 store `default1`.
It uses the stock decoder and a process-private Stagefright library for the
Samsung binary's older ABI. The advertised channel limits describe encoded
input. The tablet speaker tests used stereo output.

## Build

Extract the SM-P613 stock firmware's vendor partition. From the Android
source root, stage the five ARM64 libraries using Python 3 and GNU readelf:

```sh
python3 device/samsung/gta4xlveu/dolby/stage-blobs.py /path/to/stock/vendor
```

Use the normal `gta4xlveu` build after staging. The device makefile enables the
service when all five libraries have been staged. The inputs live in the
ignored `dolby/blobs/` directory. The normal product build can also run without
them. The decoder XML describes the component only when its store is present.

## Validation

The earlier prototype was clean-installed on an SM-P613 and played E-AC-3
multichannel sources, including JOC and 7.1, in Plex. The standalone device
probe decoded AC-3 5.1, E-AC-3 5.1/7.1 and E-AC-3 JOC to 48 kHz stereo PCM.

For this device-tree integration, run a clean build with the stock libraries
staged. Check the codec list for all three MIME types and play an example of
each in Plex. Confirm the audio playback mode in Plex and look for allocation
of the component in Android logcat.

## Source attribution

- `service.cpp` adapts the Android Open Source Project's
  [vendor Codec2 service](https://android.googlesource.com/platform/frameworks/av/+/refs/heads/main/media/codec2/hal/services/vendor.cpp).
- `p613-codec2-arm64.policy` comes from the AOSP
  [ARM64 vendor Codec2 policy](https://android.googlesource.com/platform/frameworks/av/+/refs/heads/main/media/codec2/hal/services/seccomp_policy/android.hardware.media.c2-default-arm64.policy).
  Its policy rules are unchanged.
- `media_codecs_p613_dolby.xml` adapts the `DOLBY_UDC` block from Samsung's
  SM-P613 stock `vendor/etc/media_codecs_dolby_audio.xml` and retains its AOSP
  and Dolby Laboratories notices.

The Apache 2.0 license in this directory covers the source files identified
by their notices or SPDX tags. The staged firmware libraries retain their own
licensing terms.
