#pragma once
// Tiny test harness + helper types for My_Vector tests.
// No external framework needed.

#include <iostream>
#include <stdexcept>

inline int g_checks   = 0;
inline int g_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__            \
                      << "  CHECK(" #cond ")\n";                             \
        }                                                                    \
    } while (0)

#define CHECK_THROWS(expr)                                                   \
    do {                                                                     \
        ++g_checks;                                                          \
        bool threw_ = false;                                                 \
        try { expr; } catch (...) { threw_ = true; }                         \
        if (!threw_) {                                                       \
            ++g_failures;                                                    \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__            \
                      << "  expected throw from: " #expr "\n";               \
        }                                                                    \
    } while (0)

#define RUN(test_fn)                                                         \
    do {                                                                     \
        std::cout << "[ RUN  ] " #test_fn << std::endl;                              \
        int before_ = g_failures;                                            \
        test_fn();                                                           \
        std::cout << (g_failures == before_ ? "[  OK  ] " : "[ FAIL ] ")     \
                  << #test_fn << std::endl;                                          \
    } while (0)

inline int report() {
    std::cout << "\n" << (g_checks - g_failures) << "/" << g_checks
              << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------
// Tracker: counts copies and moves so tests can tell which one happened.
// Moves are noexcept.
// ---------------------------------------------------------------------------
struct Tracker {
    int  val{};
    bool moved_from{false};

    static inline int copies = 0;
    static inline int moves  = 0;
    static void reset() { copies = 0; moves = 0; }

    Tracker() = default;
    explicit Tracker(int v) : val(v) {}

    Tracker(const Tracker& o) : val(o.val) { ++copies; }
    Tracker(Tracker&& o) noexcept : val(o.val) { o.moved_from = true; ++moves; }

    Tracker& operator=(const Tracker& o) {
        val = o.val; moved_from = false; ++copies; return *this;
    }
    Tracker& operator=(Tracker&& o) noexcept {
        val = o.val; moved_from = false; o.moved_from = true; ++moves; return *this;
    }
};

// ---------------------------------------------------------------------------
// Thrower: copy (construct or assign) throws once a countdown hits zero.
//   copies_left = -1  -> never throw (default)
//   copies_left =  N  -> the next N copies succeed, the one after throws
// Default construction never throws (needed since My_Vector uses new T[]).
// No move operations declared, so "moves" fall back to copies.
// ---------------------------------------------------------------------------
struct Thrower {
    int val{};

    static inline int copies_left = -1;

    Thrower() = default;
    explicit Thrower(int v) : val(v) {}

    Thrower(const Thrower& o) : val(o.val) { tick(); }
    Thrower& operator=(const Thrower& o) { tick(); val = o.val; return *this; }

private:
    static void tick() {
        if (copies_left == 0) throw std::runtime_error("Thrower: copy failed");
        if (copies_left > 0) --copies_left;
    }
};

// RAII guard so a failing test can't leave Thrower armed for the next test.
struct DisarmThrower {
    ~DisarmThrower() { Thrower::copies_left = -1; }
};
