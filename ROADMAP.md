# Locomotive decoder roadmap

## Now

Exercise the shared protocol in memory on the host and build the simulation for ESP32-S3 and ESP32-C3. Keep board-specific wiring and physical outputs out of this phase.

Cross-compile the separate discovery image for each target. Keep discovery traffic isolated from movement authority.

## Next

Replay the protocol vectors on isolated boards when available. Verify discovery, echo reception, expiry and rediscovery with both serial logs. Review peer authentication, durable identity and counters before enabling a wireless control path. Measure loss and latency with no motors connected.

## Later

Keep the C3 option open for space-constrained installations. Review watchdog timing, independent power cutoff, motor characterization and local fault handling before any powered motion trial.

[Current ecosystem priorities](https://github.com/railruntime/architecture/blob/main/ROADMAP.md)
