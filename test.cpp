#include "my_vector.hpp"
#include <cassert>
#include <iostream>
#include <memory>
#include <string>

// Counts live objects: catches leaks (never destroyed) and double-destroys.
struct Tracked {
    static inline int live = 0;
    std::string s;
    Tracked(std::string v = "a-string-long-enough-to-heap-allocate-xx") : s(std::move(v)) { ++live; }
    Tracked(const Tracked& o) : s(o.s) { ++live; }
    Tracked(Tracked&& o) noexcept : s(std::move(o.s)) { ++live; }
    Tracked& operator=(const Tracked&) = default;
    Tracked& operator=(Tracked&&) noexcept = default;
    ~Tracked() { --live; }
};

// Throws on the Nth construction: exercises the catch/rollback paths.
struct Thrower {
    static inline int countdown = -1;
    static inline int live = 0;
    std::string s = "a-string-long-enough-to-heap-allocate-xx";
    static void tick() { if (countdown >= 0 && countdown-- == 0) throw std::runtime_error("boom"); }
    Thrower() { tick(); ++live; }
    Thrower(const Thrower& o) : s(o.s) { tick(); ++live; }
    Thrower& operator=(const Thrower&) = default;
    ~Thrower() { --live; }
};

#define SECTION(name) std::cout << "[ok] " << name << '\n'
const std::string L = "a-string-long-enough-to-heap-allocate-xx";

int main() {
    // ---- constructors / destructor ----
    {
        My_Vector<std::string> a;                 assert(a.empty());
        My_Vector<std::string> b(5, L);           assert(b.size() == 5 && b[4] == L);
        My_Vector<std::string> c{L, "x", L};      assert(c.size() == 3 && c[1] == "x");
        My_Vector<std::string> d(c);              assert(d.size() == 3 && d[2] == L);
        My_Vector<std::string> e(std::move(d));   assert(e.size() == 3 && d.size() == 0);
        My_Vector<std::string> z(0, L);           assert(z.empty());
        My_Vector<std::string> empty_copy(a);     assert(empty_copy.empty());
    }
    SECTION("constructors");

    // ---- assignment ----
    {
        My_Vector<std::string> a{L, L}, b{"x"};
        a = b;              assert(a.size() == 1 && a[0] == "x");
        a = a;              assert(a.size() == 1);
        a = std::move(b);   assert(a.size() == 1 && b.size() == 0);
        b = a;              assert(b.size() == 1);
        My_Vector<std::string> empty;
        b = empty;          assert(b.empty());
    }
    SECTION("copy/move assignment");

    // ---- emplace_back / push_back through several reallocations ----
    {
        My_Vector<std::string> v;
        for (int i = 0; i < 100; ++i) {
            std::string& r = v.emplace_back(L + std::to_string(i));
            assert(&r == &v.back() && r == L + std::to_string(i));
        }
        assert(v.size() == 100);
        std::string s = L;
        v.push_back(s);
        v.push_back(std::move(s));
        assert(v.size() == 102);
    }
    SECTION("emplace_back/push_back growth + returned reference");

    // ---- aliasing: argument refers into the vector while it's full ----
    {
        for (int n = 1; n <= 9; ++n) {
            My_Vector<std::string> v;
            for (int i = 0; i < n; ++i) v.push_back(L + std::to_string(i));
            while (v.size() != v.capacity()) v.push_back(L);   // make it full
            v.emplace_back(v[0]);            assert(v.back() == L + "0");
            while (v.size() != v.capacity()) v.push_back(L);
            v.push_back(v[0]);               assert(v.back() == L + "0");
            while (v.size() != v.capacity()) v.push_back(L);
            v.push_back(std::move(v[0]));    assert(v.back() == L + "0");
        }
    }
    SECTION("aliasing (emplace_back/push_back of own element when full)");

    // ---- move-only type ----
    {
        My_Vector<std::unique_ptr<int>> v;
        for (int i = 0; i < 20; ++i) v.emplace_back(std::make_unique<int>(i));
        v.push_back(std::make_unique<int>(99));
        assert(*v[5] == 5 && *v.back() == 99);
        My_Vector<std::unique_ptr<int>> w(std::move(v));
        assert(w.size() == 21);
    }
    SECTION("move-only type (unique_ptr)");

    // ---- pop_back / clear / resize / reserve / at / iterators ----
    {
        My_Vector<std::string> v{L, L, L};
        v.pop_back();                         assert(v.size() == 2);
        v.resize(10);                         assert(v.size() == 10 && v[9].empty());
        v.resize(1);                          assert(v.size() == 1);
        v.resize(0);                          assert(v.empty());
        v.resize(3);                          assert(v.size() == 3);
        v.reserve(100);                       assert(v.capacity() == 100 && v.size() == 3);
        v.reserve(1);                         assert(v.capacity() == 100);
        v.clear();                            assert(v.empty() && v.capacity() == 100);
        v.push_back(L);
        bool threw = false;
        try { v.at(5); } catch (const std::out_of_range&) { threw = true; }
        assert(threw);
        int n = 0; for (auto& x : v) { (void)x; ++n; }  assert(n == 1);
        const auto& cv = v; assert(cv.front() == L && cv.at(0) == L);
        My_Vector<int> e; e.resize(0); e.resize(5); assert(e.size() == 5);
    }
    SECTION("pop_back/clear/resize/reserve/at/iterators");

    // ---- assign (all three size relationships, and aliasing) ----
    {
        My_Vector<std::string> v{L, L, L};
        v.assign(2, "x");                     assert(v.size() == 2 && v[1] == "x");
        v.assign(3, "y");                     assert(v.size() == 3 && v[2] == "y");   // within capacity
        v.assign(50, "z");                    assert(v.size() == 50 && v[49] == "z"); // realloc
        v.assign({L, "q"});                   assert(v.size() == 2 && v[1] == "q");
        v.assign({L, L, L, L});               assert(v.size() == 4);
        My_Vector<std::string> w;
        w.assign({L, L});                     assert(w.size() == 2);
        w.assign(5, w[0]);                    assert(w.size() == 5 && w[4] == L);    // alias, realloc
        w.assign(2, w[4]);                    assert(w.size() == 2 && w[1] == L);    // alias, shrink
    }
    SECTION("assign");

    // ---- object accounting (leaks / double destroy) ----
    {
        {
            My_Vector<Tracked> v;
            for (int i = 0; i < 50; ++i) v.emplace_back();
            My_Vector<Tracked> c(v); c = v; c = std::move(v);
            c.resize(5); c.resize(70); c.pop_back(); c.assign(3, Tracked{}); c.assign(40, Tracked{});
            c.assign({Tracked{}, Tracked{}}); c.clear(); c.push_back(Tracked{});
        }
        assert(Tracked::live == 0);
    }
    SECTION("object count balanced (no leaks / double destroys)");

    // ---- exception safety: throw at every construction index ----
    {
        for (int k = 0; k < 12; ++k) {
            auto attempt = [&](auto&& op) {
                Thrower::countdown = -1;
                My_Vector<Thrower> v(4, Thrower{});
                Thrower::countdown = k;
                try { op(v); } catch (const std::runtime_error&) {}
                Thrower::countdown = -1;
                for (auto& x : v) assert(x.s == L);   // everything inside must still be valid
            };
            attempt([](auto& v) { My_Vector<Thrower> c(v); });
            attempt([](auto& v) { My_Vector<Thrower> c(6, v[0]); });
            attempt([](auto& v) { My_Vector<Thrower> c{v[0], v[1], v[2]}; });
            attempt([](auto& v) { My_Vector<Thrower> c; c = v; v = c; });
            attempt([](auto& v) { v.assign(3, v[0]); });
            attempt([](auto& v) { v.assign(10, v[0]); });
            attempt([](auto& v) { v.assign({v[0], v[1], v[2], v[3]}); });
            attempt([](auto& v) { v.assign({v[0], v[1], v[2], v[3], v[0], v[1]}); });
            attempt([](auto& v) { v.reserve(20); });
            attempt([](auto& v) { for (int i = 0; i < 6; ++i) v.push_back(v[0]); });
            attempt([](auto& v) { for (int i = 0; i < 6; ++i) v.emplace_back(); });
            attempt([](auto& v) { v.resize(12); });
            assert(Thrower::live == 0);
        }
    }
    SECTION("exception safety (throw at every construction)");

    std::cout << "ALL TESTS PASSED\n";
}
