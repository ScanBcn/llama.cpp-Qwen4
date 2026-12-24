#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

// Pauses drafting for a sequence while the target keeps rejecting its drafts.
//
// A rejected draft still costs a verification batch, so with a low acceptance rate speculative decoding is slower
// than plain decoding (e.g. a draft model trained on code, asked for prose). Acceptance is measured over windows of
// `n_window` drafts; a window below `p_min` pauses drafting for `n_pause` target tokens. Each window that fails
// right after a pause doubles the next pause, up to `n_pause_max`; a window that passes resets it.
struct common_speculative_backoff {
    static constexpr int32_t n_window      = 8;
    static constexpr int32_t n_pause_min   = 32;
    static constexpr int32_t n_pause_max   = 512;

    float p_min = 0.0f; // minimum share of drafted tokens that must be accepted (0 = never pause)

    size_t n_pauses = 0; // how many times drafting was paused

    // true when the next draft must be skipped
    bool skip() {
        if (n_skip == 0) {
            return false;
        }
        n_skip--;
        return true;
    }

    // a draft of n_tokens was handed to the target
    void drafted(int32_t n_tokens) {
        n_pending = n_tokens;
    }

    // the target accepted n_accepted tokens of the last draft
    void accepted(int32_t n_accepted) {
        if (p_min <= 0.0f || n_pending == 0) {
            return; // disabled, or the rest of a draft that was already counted
        }
        n_gen += n_pending;
        n_acc += n_accepted;
        n_pending = 0;
        if (++n_drafts < n_window) {
            return;
        }
        if ((float) n_acc < p_min * (float) n_gen) {
            n_skip  = n_pause;
            n_pause = std::min(n_pause * 2, n_pause_max);
            n_pauses++;
        } else {
            n_pause = n_pause_min;
        }
        n_drafts = n_gen = n_acc = 0;
    }

    // a new prompt: forget everything but the configuration and the pause counter
    void reset() {
        n_drafts = n_gen = n_acc = n_pending = n_skip = 0;
        n_pause  = n_pause_min;
    }

private:
    int32_t n_drafts  = 0; // drafts in the current window
    int32_t n_gen     = 0; // tokens drafted in the current window
    int32_t n_acc     = 0; // tokens accepted in the current window
    int32_t n_pending = 0; // size of the draft waiting for its verdict
    int32_t n_skip    = 0; // drafts still to skip
    int32_t n_pause   = n_pause_min;
};
