#include "../common/speculative-backoff.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>

// feeds `n` drafts of 3 tokens with `n_accepted` accepted each; returns how many of them were skipped
static int feed(common_speculative_backoff & backoff, int n, int n_accepted) {
    int skipped = 0;
    for (int i = 0; i < n; ++i) {
        if (backoff.skip()) {
            skipped++;
            continue;
        }
        backoff.drafted(3);
        backoff.accepted(n_accepted);
    }
    return skipped;
}

static void test_disabled_never_pauses() {
    common_speculative_backoff backoff;
    assert(feed(backoff, 1000, 0) == 0);
    assert(backoff.n_pauses == 0);
}

static void test_good_drafts_never_pause() {
    common_speculative_backoff backoff;
    backoff.p_min = 0.35f;
    assert(feed(backoff, 1000, 2) == 0);
    assert(backoff.n_pauses == 0);
}

static void test_rejected_drafts_pause_and_pauses_double() {
    common_speculative_backoff backoff;
    backoff.p_min = 0.35f;
    const int window = common_speculative_backoff::n_window;
    assert(feed(backoff, window, 0) == 0);                      // the first window is always measured
    assert(feed(backoff, 32 + window, 0) == 32);                // paused 32 tokens, then a second window
    assert(feed(backoff, 64 + window, 0) == 64);                // which failed too: 64 tokens
    assert(backoff.n_pauses == 3);
    assert(feed(backoff, 100000, 0) > 90000);                   // capped: nearly all drafts are skipped
}

static void test_pause_resets_after_a_good_window() {
    common_speculative_backoff backoff;
    backoff.p_min = 0.35f;
    const int window = common_speculative_backoff::n_window;
    feed(backoff, window, 0);
    feed(backoff, 32 + window, 0);                              // the next pause would be 64
    assert(feed(backoff, 64 + window, 3) == 64);                // a good window
    assert(feed(backoff, window, 0) == 0);
    assert(feed(backoff, 32 + 1, 0) == 32);                     // back to the shortest pause
}

static void test_reused_draft_counts_once() {
    common_speculative_backoff backoff;
    backoff.p_min = 0.35f;
    backoff.drafted(3);
    for (int i = 0; i < 100; ++i) {
        backoff.accepted(0);                                    // verdicts on the rest of the same draft
    }
    assert(!backoff.skip());
}

static void test_reset_resumes_drafting() {
    common_speculative_backoff backoff;
    backoff.p_min = 0.35f;
    feed(backoff, common_speculative_backoff::n_window, 0);
    backoff.reset();
    assert(!backoff.skip());
}

int main() {
    test_disabled_never_pauses();
    test_good_drafts_never_pause();
    test_rejected_drafts_pause_and_pauses_double();
    test_pause_resets_after_a_good_window();
    test_reused_draft_counts_once();
    test_reset_resumes_drafting();
    printf("OK\n");
    return 0;
}
