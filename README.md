# RailRuntime — Locomotive decoder

Own onboard motion control and telemetry. Accept target speed from an authorized controller. Hardware owns motor characterization and driver selection.

## Status

Experimental ESP-IDF application. The ESP32-S3 is the provisional default and the ESP32-C3 is a second compile target. No particular board or pinout is required.

**Default simulation image.** On startup, the application runs one in-memory exchange and logs success or failure, then returns. The decoder receives simulated demand, loses a Stop packet and receives a delayed heartbeat. The check verifies that the original ticket bounds authorization and that a replay cannot restart the decoder. No GPIO, physical feedback, motor driver or radio is configured by the application. The IDs, boot counter, feedback and clock ticks are synthetic and must stay isolated from real equipment.

[Component roadmap](ROADMAP.md) · [System proposal](https://github.com/railruntime/architecture/blob/main/SYSTEM_CONTEXT.md) · [Contributing](https://github.com/railruntime/.github/blob/main/CONTRIBUTING.md)

## Build and test

The shared C++ sources live in [railruntime/protocol](https://github.com/railruntime/protocol). Place that checkout beside this repository at the commit in [protocol.rev](protocol.rev). For another location, set `RAILRUNTIME_PROTOCOL` to an absolute checkout path. The scripts use the local files directly, so you can test protocol changes before updating the pin.

Run from this repository with a C++17 compiler. The host check uses the same simulation function as the device entry point.

```sh
test "$(git -C "${RAILRUNTIME_PROTOCOL:-../protocol}" rev-parse HEAD)" = "$(cat protocol.rev)"
test/host.sh
```

Activate ESP-IDF 6.1.1 with toolchains for your chosen targets. Build without flashing or connecting a board.

```sh
. "$IDF_PATH/export.sh"
test/build.sh esp32s3
test/build.sh esp32c3
```

Each target has its own configuration and artifacts under `build-<target>/`. The [CI workflow](.github/workflows/firmware.yml) checks out the pinned protocol commit, runs host tests and builds both targets. Publish the protocol revision before triggering remote builds. No binaries are distributed.

Local checks cover the host simulation and cross-compilation. Hardware boot, radio performance, timing and physical behavior remain untested.

## Optional ESP-NOW discovery image

This separate application transmits cleartext discovery beacons and echoes on channel 1 when run. It has no locomotive control code. Compile it with the same ESP-IDF environment as above.

```sh
test/build.sh esp32s3 discovery
test/build.sh esp32c3 discovery
```

Outputs live under `build-<target>-discovery/`. The bench defaults advertise `decoder-1` and look for `throttle-1`. For multiple sets, configure unique matching IDs in both images using the RailRuntime bench discovery menu. For example, after building the S3 image, run this from the repository root and rebuild.

```sh
idf.py -C discovery -B "$PWD/build-esp32s3-discovery" menuconfig
```

Registration is temporary and unauthenticated. A newer beacon refreshes the entry. Five seconds of silence removes it. An echo indicates a round trip only. Keep the bench isolated from motors and track power. Follow the [discovery checklist](https://github.com/railruntime/protocol/blob/819f6bbe050d2446677bda41cb9f99baa2190efb/DISCOVERY.md) when boards are available.

## Optional pairing diagnostic

Build a separate image for wired enrollment and encrypted ESP-NOW peer checks.

```sh
test/build.sh esp32s3 pairing
test/build.sh esp32c3 pairing
```

Outputs are in `build-<target>-pairing/`. Use the [pairing and revocation guide](https://github.com/railruntime/protocol/blob/819f6bbe050d2446677bda41cb9f99baa2190efb/PAIRING.md) from the pinned protocol checkout. This profile generates a persistent local identity and stores one peer record in NVS. It does not use the discovery labels or grant control. Local serial provisioning and flash storage are unencrypted. Use only on a trusted bench without motors. No physical pairing tests have been performed.

## Optional wireless simulation

Build with `test/build.sh esp32s3 wireless` or `test/build.sh esp32c3 wireless`. Outputs are in `build-<target>-wireless/`. Use the same paired boards and preserve their NVS storage. No keys are embedded in the image.

Use the decoder console to type `offer`. Local `stop` and `trip` inhibit the simulated output. After `clear`, make a fresh offer. The ten-second manual supervision window is for testing only. Keep all motor hardware disconnected. Read the [wireless exercise and recovery checks](https://github.com/railruntime/protocol/blob/819f6bbe050d2446677bda41cb9f99baa2190efb/WIRELESS.md) before a bench trial.

The decoder sends authenticated samples of its simulated output at a nominal 2 Hz. Sampling does not extend the supervision window. See the [desktop bench guide](https://github.com/railruntime/protocol/blob/819f6bbe050d2446677bda41cb9f99baa2190efb/reference/bench/README.md) for the dual-console setup.

## License

[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)

RailRuntime firmware and supporting code are licensed under [GNU GPL version 3 only](LICENSE) (`GPL-3.0-only`). No linking exception is granted. Review the exact SDK, radio libraries and corresponding source before distributing a binary. See the [firmware checklist](https://github.com/railruntime/architecture/blob/main/LICENSE_REVIEW.md#firmware-distribution).

General documentation, including this README, is [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt). Third-party materials retain their own terms. See the [brand policy](https://github.com/railruntime/branding/blob/main/BRAND_USAGE.md) for names and marks.

## Identify installed firmware

On the pairing and wireless images, send `RR VERSION` at 115200 baud or use Devices → Firmware in the server. Compare the role, chip target, image type and both source revisions with the intended build. See the [version format](https://github.com/railruntime/protocol/blob/819f6bbe050d2446677bda41cb9f99baa2190efb/FIRMWARE.md).

**Storage change.** The previous protocol pin used a separate epoch and 103-byte record. This revision requires the combined 111-byte record. Older records block startup. Review [storage recovery](https://github.com/railruntime/protocol/blob/819f6bbe050d2446677bda41cb9f99baa2190efb/PAIRING.md#power-loss-and-recovery) before updating. Use fresh isolated test boards with matching images. There is no automatic migration or erase.

## Board interface

The default simulation uses [Board and Controller](main/board.hpp). A board adapter samples local stop, fault and motion, accepts signed demand in thousandths and eight logical output levels, and provides an independent disable operation. Unknown motion remains unknown. An adapter must implement idempotent disable and leave outputs disabled during startup. Call poll even when the radio is silent. The controller advances its own supervision clock before evaluating requests.

Failed reads, local faults and failed output writes trip the decoder. A failed output write suppresses the acknowledgement. Clearing a trip requires an explicit local reset with a healthy sample and confirmed standstill. Clearing or releasing a stop does not restore authority. The simulation runs entirely in memory. No motor driver, pin mapping, feedback circuit or cutoff timing has been validated. The separate wireless diagnostic remains simulated.
