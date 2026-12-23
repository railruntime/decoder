// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "control.hpp"

namespace railruntime::decoder {

// A failed sample is a fault. Unknown motion is a valid observation and
// never substitutes for confirmed standstill.
struct Inputs {
    wire::Motion motion{wire::Motion::unknown};
    bool stop{};
    bool fault{};
};

struct Outputs {
    std::int16_t demand{};  // signed per mille, never a raw PWM value
    control::Levels functions{};
};

class Board {
public:
    virtual bool sample(Inputs&) noexcept = 0;
    virtual bool apply(const Outputs&) noexcept = 0;
    // Independent of the normal output write path. Clear all channels.
    virtual void disable() noexcept = 0;
protected:
    ~Board() = default;
};

class Controller {
public:
    Controller(Board& board, std::string_view id, control::Tick boot,
               control::Tick window) noexcept : board_(board), state_(id, boot, window) {
        board_.disable();
    }
    ~Controller() { board_.disable(); }

    const control::Decoder& state() const noexcept { return state_; }

    // Called even without inbound radio traffic. No server or transport timer.
    void poll(control::Tick now) noexcept {
        if (sample(now)) publish();
    }

    [[nodiscard]] control::Outbound offer(control::Peer peer, control::Tick now) noexcept {
        if (!sample(now) || !state_.inhibited()) return {};
        return state_.authorize(peer, now);
    }

    [[nodiscard]] control::Outbound receive(const wire::Message& message, control::Peer peer,
                                            control::Tick now) noexcept {
        if (!sample(now)) return {};
        auto reply = state_.receive(message, peer, now, inputs_.motion);
        // Never return a successful drive acknowledgement after a failed write.
        if (!publish()) return {};
        return reply;
    }

    // Local reset only. A new offer and claim are still required.
    bool reset_trip(control::Tick now) noexcept {
        if (!state_.tripped() || !sample(now) || inputs_.motion != wire::Motion::stationary ||
            state_.exhausted()) return false;
        state_.clear_trip();
        return true;
    }

private:
    bool sample(control::Tick now) noexcept {
        state_.advance(now);
        inputs_ = {};
        const bool valid = board_.sample(inputs_);
        if (!valid || inputs_.fault) {
            state_.trip();
        } else if (inputs_.stop) {
            state_.inhibit();
        }
        if (state_.inhibited()) board_.disable();
        return valid && !inputs_.stop && !inputs_.fault && !state_.exhausted();
    }

    bool publish() noexcept {
        if (state_.inhibited()) {
            board_.disable();
            return true;
        }
        if (board_.apply({state_.demand(), state_.levels()})) return true;
        state_.trip();
        board_.disable();
        return false;
    }

    Board& board_;
    control::Decoder state_;
    Inputs inputs_{};
};

}  // namespace railruntime::decoder
