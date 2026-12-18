// Tests for My_Vector<T>::reserve
//
// Build (sanitizers strongly recommended - they turn silent memory bugs into
// loud errors):
//   g++ -std=c++20 -g -fsanitize=address,undefined test_reserve.cpp -o test_reserve
//   ./test_reserve
//
// Assumes My_Vector has: default ctor, size(), capacity(), operator[],
// push_back(const T&), push_back(T&&), reserve(size_type).
// Change the include below to match your header name.

#include "my_vector.hpp"
#include "test_helpers.h"

#include <string>

// --- basic behaviour --------------------------------------------------------

void reserve_on_empty_vector() {
    My_Vector<int> v;
    v.reserve(10);
    CHECK(v.capacity() >= 10);
    CHECK(v.size() == 0);
}

void reserve_grows_capacity_and_keeps_size() {
    My_Vector<int> v;
    v.reserve(5);                         // don't depend on push_back growth
    for (int i = 0; i < 5; ++i) v.push_back(i);
    v.reserve(100);
    CHECK(v.capacity() >= 100);
    CHECK(v.size() == 5);
}

void reserve_preserves_elements() {
    My_Vector<std::string> v;
    v.reserve(5);
    // Long strings, so they live on the heap (no small-string optimization).
    for (int i = 0; i < 5; ++i)
        v.push_back(std::string(50, static_cast<char>('a' + i)));
    v.reserve(64);
    CHECK(v.size() == 5);
    for (int i = 0; i < 5; ++i)
        CHECK(v[i] == std::string(50, static_cast<char>('a' + i)));
}

// --- no-op cases ------------------------------------------------------------

void reserve_smaller_does_not_shrink() {
    My_Vector<int> v;
    v.reserve(50);
    auto cap = v.capacity();
    v.reserve(10);
    CHECK(v.capacity() == cap);
}

void reserve_equal_is_noop_and_keeps_buffer() {
    My_Vector<int> v;
    v.reserve(8);
    v.push_back(42);
    const int* before = &v[0];
    v.reserve(v.capacity());              // same capacity -> no reallocation
    CHECK(&v[0] == before);               // buffer must not have moved
    CHECK(v[0] == 42);
}

void reserve_zero_on_empty_is_noop() {
    My_Vector<int> v;
    auto cap = v.capacity();
    v.reserve(0);
    CHECK(v.capacity() == cap);
    CHECK(v.size() == 0);
}

// --- exception safety (strong guarantee) ------------------------------------

void reserve_throwing_copy_leaves_vector_unchanged() {
    DisarmThrower guard;
    My_Vector<Thrower> v;
    v.reserve(5);
    for (int i = 0; i < 5; ++i) v.push_back(Thrower(i));
    auto cap = v.capacity();

    Thrower::copies_left = 2;             // 3rd element copy throws
    CHECK_THROWS(v.reserve(100));
    Thrower::copies_left = -1;

    // Strong guarantee: as if reserve was never called.
    CHECK(v.size() == 5);
    CHECK(v.capacity() == cap);
    for (int i = 0; i < 5; ++i) CHECK(v[i].val == i);
}

void reserve_throwing_on_first_copy() {
    DisarmThrower guard;
    My_Vector<Thrower> v;
    v.reserve(3);
    for (int i = 0; i < 3; ++i) v.push_back(Thrower(i));
    auto cap = v.capacity();

    Thrower::copies_left = 0;             // very first copy throws
    CHECK_THROWS(v.reserve(10));
    Thrower::copies_left = -1;

    CHECK(v.size() == 3);
    CHECK(v.capacity() == cap);
    for (int i = 0; i < 3; ++i) CHECK(v[i].val == i);
}

void vector_still_usable_after_failed_reserve() {
    DisarmThrower guard;
    My_Vector<Thrower> v;
    v.reserve(4);
    for (int i = 0; i < 4; ++i) v.push_back(Thrower(i));

    Thrower::copies_left = 1;
    CHECK_THROWS(v.reserve(20));
    Thrower::copies_left = -1;

    v.reserve(20);                        // should now succeed normally
    CHECK(v.capacity() >= 20);
    v.push_back(Thrower(99));
    CHECK(v.size() == 5);
    CHECK(v[4].val == 99);
    for (int i = 0; i < 4; ++i) CHECK(v[i].val == i);
}

// --- copy vs move (informational until you switch to move_if_noexcept) ------

void reserve_moves_noexcept_types() {
    // Tracker's move is noexcept, so once reserve uses move_if_noexcept it
    // should move every element and copy none. With plain copying this fails;
    // that's expected until you make the change.
    My_Vector<Tracker> v;
    v.reserve(4);
    for (int i = 0; i < 4; ++i) v.push_back(Tracker(i));
    Tracker::reset();
    v.reserve(64);
    CHECK(Tracker::copies == 0);
    CHECK(Tracker::moves == 4);
    for (int i = 0; i < 4; ++i) CHECK(v[i].val == i);
}

int main() {
    RUN(reserve_on_empty_vector);
    RUN(reserve_grows_capacity_and_keeps_size);
    RUN(reserve_preserves_elements);
    RUN(reserve_smaller_does_not_shrink);
    RUN(reserve_equal_is_noop_and_keeps_buffer);
    RUN(reserve_zero_on_empty_is_noop);
    RUN(reserve_throwing_copy_leaves_vector_unchanged);
    RUN(reserve_throwing_on_first_copy);
    RUN(vector_still_usable_after_failed_reserve);
    RUN(reserve_moves_noexcept_types);
    return report();
}
