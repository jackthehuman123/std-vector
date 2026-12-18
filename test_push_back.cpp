// Tests for My_Vector<T>::push_back (both overloads)
//
// Build (sanitizers strongly recommended - the aliasing and empty-vector tests
// may "pass" by luck without them):
//   g++ -std=c++20 -g -fsanitize=address,undefined test_push_back.cpp -o test_push_back
//   ./test_push_back
//
// Assumes My_Vector has: default ctor, size(), capacity(), operator[],
// push_back(const T&), push_back(T&&), reserve(size_type).
// Change the include below to match your header name.

#include "my_vector.hpp"
#include "test_helpers.h"

#include <string>
#include <utility>

// --- basic behaviour --------------------------------------------------------

void push_back_into_empty_vector() {
    My_Vector<int> v;                     // capacity starts at 0
    v.push_back(7);
    CHECK(v.size() == 1);
    CHECK(v.capacity() >= 1);
    CHECK(v[0] == 7);
}

void push_back_many_grows_correctly() {
    My_Vector<int> v;
    for (int i = 0; i < 1000; ++i) v.push_back(i);
    CHECK(v.size() == 1000);
    CHECK(v.capacity() >= 1000);
    bool all_ok = true;
    for (int i = 0; i < 1000; ++i)
        if (v[i] != i) all_ok = false;
    CHECK(all_ok);
}

void push_back_strings_survive_growth() {
    My_Vector<std::string> v;
    for (int i = 0; i < 100; ++i)
        v.push_back("element number " + std::to_string(i) + " with padding....");
    CHECK(v.size() == 100);
    bool all_ok = true;
    for (int i = 0; i < 100; ++i)
        if (v[i] != "element number " + std::to_string(i) + " with padding....")
            all_ok = false;
    CHECK(all_ok);
}

void push_back_into_reserved_space_keeps_buffer() {
    My_Vector<int> v;
    v.reserve(10);
    v.push_back(1);
    const int* before = &v[0];
    for (int i = 2; i <= 10; ++i) v.push_back(i);   // fills exactly to capacity
    CHECK(&v[0] == before);               // no reallocation should have happened
    CHECK(v.size() == 10);
}

// --- lvalue vs rvalue overload ----------------------------------------------

void push_back_lvalue_copies_and_leaves_source() {
    My_Vector<Tracker> v;
    v.reserve(4);                         // avoid growth noise in the counts
    Tracker t(5);
    Tracker::reset();
    v.push_back(t);
    CHECK(Tracker::copies == 1);
    CHECK(Tracker::moves == 0);
    CHECK(!t.moved_from);
    CHECK(t.val == 5);
    CHECK(v[0].val == 5);
}

void push_back_rvalue_moves() {
    My_Vector<Tracker> v;
    v.reserve(4);
    Tracker t(9);
    Tracker::reset();
    v.push_back(std::move(t));
    CHECK(Tracker::moves == 1);
    CHECK(Tracker::copies == 0);
    CHECK(t.moved_from);
    CHECK(v[0].val == 9);
}

void push_back_temporary_moves() {
    My_Vector<Tracker> v;
    v.reserve(4);
    Tracker::reset();
    v.push_back(Tracker(3));
    CHECK(Tracker::copies == 0);
    CHECK(v[0].val == 3);
}

// --- aliasing: pushing an element of the vector into itself -----------------

void push_back_own_element_lvalue_when_full() {
    My_Vector<std::string> v;
    const std::string first(64, 'x');     // heap-allocated string
    v.push_back(first);
    while (v.size() < v.capacity()) v.push_back(std::string(64, 'y'));
    // v is now exactly full, so the next push_back must reallocate.
    v.push_back(v[0]);                    // `value` refers INTO the old buffer
    CHECK(v[v.size() - 1] == first);
    CHECK(v[0] == first);
}

void push_back_own_element_rvalue_when_full() {
    My_Vector<std::string> v;
    const std::string first(64, 'x');
    v.push_back(first);
    while (v.size() < v.capacity()) v.push_back(std::string(64, 'y'));
    v.push_back(std::move(v[0]));         // v[0] becomes moved-from; that's fine
    CHECK(v[v.size() - 1] == first);
}

void push_back_own_element_when_not_full() {
    My_Vector<std::string> v;
    v.reserve(8);
    v.push_back(std::string(64, 'q'));
    v.push_back(v[0]);                    // no reallocation, should just work
    CHECK(v.size() == 2);
    CHECK(v[1] == std::string(64, 'q'));
}

// --- exception safety -------------------------------------------------------

void push_back_throwing_copy_keeps_size() {
    DisarmThrower guard;
    My_Vector<Thrower> v;
    v.reserve(10);                        // plenty of room, no reallocation
    for (int i = 0; i < 3; ++i) v.push_back(Thrower(i));

    Thrower t(99);
    Thrower::copies_left = 0;             // the copy into the slot throws
    CHECK_THROWS(v.push_back(t));
    Thrower::copies_left = -1;

    CHECK(v.size() == 3);                 // the failed element must not count
    for (int i = 0; i < 3; ++i) CHECK(v[i].val == i);
}

void push_back_throwing_rvalue_keeps_size() {
    // Thrower has no move ops, so push_back(T&&) copy-assigns underneath.
    DisarmThrower guard;
    My_Vector<Thrower> v;
    v.reserve(10);
    for (int i = 0; i < 3; ++i) v.push_back(Thrower(i));

    Thrower t(99);
    Thrower::copies_left = 0;
    CHECK_THROWS(v.push_back(std::move(t)));
    Thrower::copies_left = -1;

    CHECK(v.size() == 3);
}

void push_back_throwing_during_growth_leaves_vector_intact() {
    DisarmThrower guard;
    My_Vector<Thrower> v;
    v.reserve(4);
    for (int i = 0; i < 4; ++i) v.push_back(Thrower(i));   // exactly full
    auto cap = v.capacity();

    Thrower t(99);
    Thrower::copies_left = 2;             // reserve's 3rd element copy throws
    CHECK_THROWS(v.push_back(t));
    Thrower::copies_left = -1;

    CHECK(v.size() == 4);
    CHECK(v.capacity() == cap);
    for (int i = 0; i < 4; ++i) CHECK(v[i].val == i);
}

int main() {
    RUN(push_back_into_empty_vector);
    RUN(push_back_many_grows_correctly);
    RUN(push_back_strings_survive_growth);
    RUN(push_back_into_reserved_space_keeps_buffer);
    RUN(push_back_lvalue_copies_and_leaves_source);
    RUN(push_back_rvalue_moves);
    RUN(push_back_temporary_moves);
    RUN(push_back_own_element_lvalue_when_full);
    RUN(push_back_own_element_rvalue_when_full);
    RUN(push_back_own_element_when_not_full);
    RUN(push_back_throwing_copy_keeps_size);
    RUN(push_back_throwing_rvalue_keeps_size);
    RUN(push_back_throwing_during_growth_leaves_vector_intact);
    return report();
}
