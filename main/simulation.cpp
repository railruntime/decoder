// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"
#include "loopback.hpp"

namespace railruntime::decoder {

// Standalone case S9. Ticks are synthetic and the demand never drives an output.
bool self_test() noexcept {
    using namespace control;
    using simulation::loopback;
    Decoder decoder{"77", 1, 10};
    Throttle cab{"A", "77", 1, 10, 0};
    constexpr Peer peer{"A", true, true};
    if (!decoder.inhibited()) return false;

    const auto offer = loopback(decoder.authorize(peer, 0));
    if (!offer) return false;
    const auto claim = loopback(cab.claim(*offer, "77", 0));
    if (!claim) return false;
    const auto grant = loopback(decoder.receive(*claim, peer, 1));
    if (!grant || !cab.acknowledge(*grant, "77", 1) || decoder.demand()) return false;

    const auto drive = loopback(cab.drive(250, 2));
    if (!drive) return false;
    const auto ack = loopback(decoder.receive(*drive, peer, 3, wire::Motion::stationary));
    if (!ack || !cab.acknowledge(*ack, "77", 3) || decoder.demand() != 250) return false;

    const auto delayed = loopback(cab.heartbeat(4));
    if (!delayed || !cab.stop(5)) return false;  // Drop Stop in the simulated link.
    const auto late = loopback(decoder.receive(*delayed, peer, 10));
    if (!late || cab.acknowledge(*late, "77", 10) || decoder.deadline() != 13) return false;
    decoder.advance(13);
    if (!decoder.inhibited() || decoder.demand()) return false;

    // Replaying a command after expiry cannot restore authority.
    const auto replay = loopback(decoder.receive(*drive, peer, 14, wire::Motion::stationary));
    return replay && decoder.inhibited() && !decoder.demand();
}

}  // namespace railruntime::decoder
