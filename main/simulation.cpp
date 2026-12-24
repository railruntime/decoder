// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"
#include "board.hpp"
#include "loopback.hpp"

namespace railruntime::decoder {

namespace {
struct MemoryBoard final : Board {
    Outputs outputs{};
    bool sample(Inputs& in) noexcept override {
        in.motion = wire::Motion::stationary;
        return true;
    }
    bool apply(const Outputs& next) noexcept override {
        outputs = next;
        return true;
    }
    void disable() noexcept override { outputs = {}; }
};
}  // namespace

// Standalone case S9. Ticks are synthetic and the demand never drives an output.
bool self_test() noexcept {
    using namespace control;
    using simulation::loopback;
    MemoryBoard board;
    Controller device{board, "77", 1, 10};
    const auto& decoder = device.state();
    Throttle cab{"A", "77", 1, 10, 0};
    constexpr Peer peer{"A", true, true};
    if (!decoder.inhibited()) return false;

    const auto offer = loopback(device.offer(peer, 0));
    if (!offer) return false;
    const auto claim = loopback(cab.claim(*offer, "77", 0));
    if (!claim) return false;
    const auto grant = loopback(device.receive(*claim, peer, 1));
    if (!grant || !cab.acknowledge(*grant, "77", 1) || decoder.demand()) return false;

    const auto drive = loopback(cab.drive(250, 2));
    if (!drive) return false;
    const auto ack = loopback(device.receive(*drive, peer, 3));
    if (!ack || !cab.acknowledge(*ack, "77", 3) || board.outputs.demand != 250) return false;

    const auto delayed = loopback(cab.heartbeat(4));
    if (!delayed || !cab.stop(5)) return false;  // Drop Stop in the simulated link.
    const auto late = loopback(device.receive(*delayed, peer, 10));
    if (!late || cab.acknowledge(*late, "77", 10) || decoder.deadline() != 13) return false;
    device.poll(13);
    if (!decoder.inhibited() || board.outputs.demand) return false;

    // Replaying a command after expiry cannot restore authority.
    const auto replay = loopback(device.receive(*drive, peer, 14));
    return replay && decoder.inhibited() && !decoder.demand();
}

}  // namespace railruntime::decoder
