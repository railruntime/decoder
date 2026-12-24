# Locomotive decoder roadmap

## Now
The desktop roster bench exercises speed limits, per-unit calibration and momentum. On-device simulations retain direct response. Verify physical braking and standstill feedback separately.

Exercise local stop, motion feedback, watchdog and output failure through a board-independent interface in the default simulation. Hardware adapters remain open.

Exercise the shared protocol in memory on the host and build the simulation for ESP32-S3 and ESP32-C3. Keep board-specific wiring and physical outputs out of this phase.

Cross-compile the separate discovery image for each target. Keep discovery traffic isolated from movement authority.

Pairing is a separate diagnostic image. Check wired approval, authenticated peer responses and local revocation without connecting the control state machine.

The optional wireless simulation uses saved pairing data to authenticate control packets. The simulated demand stays in memory.

The wireless profile now supports authenticated telemetry and the desktop bench. Compare the two consoles during a simulated interruption.

## Next

Compare installed pairing and wireless revisions with the build checkout before and after USB updates on isolated boards.

Replay the protocol vectors on isolated boards when available. Verify discovery, echo reception, expiry and rediscovery with both serial logs. Test persistence and interrupted enrollment. Review storage protection, per-command authentication and durable counters on isolated devices before considering any physical control path. Measure loss and latency with no motors connected.

## Later

Keep the C3 option open for space-constrained installations. Review watchdog timing, independent power cutoff, motor characterization and local fault handling before any powered motion trial.

[Current ecosystem priorities](https://github.com/railruntime/architecture/blob/main/ROADMAP.md)
