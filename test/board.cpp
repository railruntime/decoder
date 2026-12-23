// SPDX-License-Identifier: GPL-3.0-only
#include "board.hpp"
#include <cassert>

using namespace railruntime;
using namespace railruntime::decoder;
namespace {
struct Fake final : Board {
    Inputs inputs{wire::Motion::stationary};
    Outputs outputs{};
    bool readable{true}, writable{true}, disabled{};
    bool sample(Inputs& in) noexcept override {
        in = inputs;
        return readable;
    }
    bool apply(const Outputs& next) noexcept override {
        disabled = false;
        outputs = next;
        return writable;
    }
    void disable() noexcept override {
        disabled = true;
        outputs = {};
    }
};

struct Session {
    Fake board;
    Controller decoder{board, "77", 1, 10};
    control::Throttle cab{"A", "77", 1, 10, 0};
    control::Peer peer{"A", true, true};

    Session() {
        assert(board.disabled);
        auto offer = decoder.offer(peer, 0);
        assert(offer);
        send(cab.claim(*offer, "77", 0), 1);
        send(cab.drive(350, 2), 2);
        send(cab.function(8, 3), 3);
        assert(board.outputs.functions[0] == 100 && board.outputs.demand == 350);
    }
    void send(control::Outbound packet, control::Tick now) {
        assert(packet);
        auto reply = decoder.receive(*packet, peer, now);
        assert(reply && cab.acknowledge(*reply, "77", now));
    }
    void off() {
        assert(board.disabled && !board.outputs.demand && decoder.state().inhibited());
        for (int level : board.outputs.functions) assert(!level);
    }
};
}  // namespace

void check_board() {
    {
        Session s;
        s.board.inputs.stop = true;
        s.decoder.poll(4);
        s.off();
        assert(!s.decoder.offer(s.peer, 5));
        s.board.inputs.stop = false;
        s.decoder.poll(6);
        s.off();
    }
    for (bool failed_read : {false, true}) {
        Session s;
        s.board.readable = !failed_read;
        s.board.inputs.fault = !failed_read;
        s.decoder.poll(4);
        s.off();
        assert(s.decoder.state().tripped() && !s.decoder.reset_trip(5));
        s.board.readable = true;
        s.board.inputs.fault = false;
        s.board.inputs.motion = wire::Motion::unknown;
        assert(!s.decoder.reset_trip(6) && !s.decoder.offer(s.peer, 6));
        s.board.inputs.motion = wire::Motion::stationary;
        assert(s.decoder.reset_trip(7));
        s.off();
        assert(s.decoder.offer(s.peer, 8));
    }
    {
        Session s;
        s.board.writable = false;
        auto packet = s.cab.drive(500, 4);
        assert(packet && !s.decoder.receive(*packet, s.peer, 4));
        assert(s.decoder.state().tripped());
        s.off();
    }
    {
        Session s;
        s.decoder.poll(s.decoder.state().deadline());
        s.off();
    }
    {
        Session s;
        s.decoder.poll(1);
        s.off();
        assert(s.decoder.state().exhausted());
    }
}
