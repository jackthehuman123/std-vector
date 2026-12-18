// Tests for My_Vector::assign
//   1) void assign(size_type count, const T& value);
//   2) template <class InputIt> void assign(InputIt first, InputIt last);
//
// Build with: clang++ -std=c++20 -g -O0 -fsanitize=address,undefined ...

#include <cassert>
#include <list>
#include <string>
#include <vector>
#include "my_vector.hpp"   // adjust to your header name

// Helper: element-by-element comparison against std::vector
template <typename T>
static bool same(const My_Vector<T>& mine, const std::vector<T>& ref) {
    if (mine.size() != ref.size()) return false;
    for (std::size_t i = 0; i < ref.size(); ++i)
        if (mine[i] != ref[i]) return false;
    return true;
}

// Long strings live on the heap (no small-string optimization), so ASan
// will catch it if assign forgets to destroy/copy elements properly.
static const std::string A(40, 'a');
static const std::string B(40, 'b');

void assign_count_value_test() {
    // into an empty vector
    {
        My_Vector<int> v;
        v.assign(3, 7);                       // must pick (count, value), NOT the iterator overload
        assert(same(v, {7, 7, 7}));
    }
    // shrink: fewer elements than before
    {
        My_Vector<int> v{1, 2, 3, 4, 5};
        v.assign(2, 9);
        assert(same(v, {9, 9}));
    }
    // same size: overwrite in place
    {
        My_Vector<int> v{1, 2, 3};
        v.assign(3, 0);
        assert(same(v, {0, 0, 0}));
    }
    // grow past current capacity (forces reallocation)
    {
        My_Vector<int> v{1};
        v.assign(100, 4);
        assert(v.size() == 100);
        assert(v.capacity() >= 100);
        for (int x : v) assert(x == 4);
    }
    // count == 0 empties the vector
    {
        My_Vector<int> v{1, 2, 3};
        v.assign(0, 5);
        assert(v.size() == 0);
        assert(v.begin() == v.end());
    }
    // non-trivial type: old strings must be destroyed, new ones copied
    {
        My_Vector<std::string> v{A, A, A, A};
        v.assign(2, B);
        assert(same(v, {B, B}));
        v.assign(6, A);
        assert(same(v, {A, A, A, A, A, A}));
    }
}

void assign_range_test() {
    // from a std::vector (random-access iterators)
    {
        std::vector<int> src{10, 20, 30, 40};
        My_Vector<int> v{1, 2};
        v.assign(src.begin(), src.end());
        assert(same(v, src));
    }
    // from another My_Vector (your own iterators = T*)
    {
        My_Vector<int> src{5, 6, 7};
        My_Vector<int> v;
        v.assign(src.begin(), src.end());
        assert(same(v, {5, 6, 7}));
        assert(v.data() != src.data());       // must be a copy, not shared storage
    }
    // from a std::list (only bidirectional: no `last - first`)
    {
        std::list<int> src{3, 1, 4, 1, 5};
        My_Vector<int> v{9, 9, 9, 9, 9, 9, 9, 9};
        v.assign(src.begin(), src.end());
        assert(same(v, {3, 1, 4, 1, 5}));
    }
    // from a raw array (iterators are plain pointers)
    {
        int arr[] = {8, 6, 7};
        My_Vector<int> v;
        v.assign(arr, arr + 3);
        assert(same(v, {8, 6, 7}));
    }
    // sub-range
    {
        std::vector<int> src{0, 1, 2, 3, 4, 5};
        My_Vector<int> v;
        v.assign(src.begin() + 2, src.begin() + 5);
        assert(same(v, {2, 3, 4}));
    }
    // empty range empties the vector
    {
        std::vector<int> src;
        My_Vector<int> v{1, 2, 3};
        v.assign(src.begin(), src.end());
        assert(v.size() == 0);
    }
    // non-trivial type, shrinking then growing
    {
        std::vector<std::string> small{B};
        std::vector<std::string> big{A, B, A, B, A};
        My_Vector<std::string> v{A, A, A};
        v.assign(small.begin(), small.end());
        assert(same(v, small));
        v.assign(big.begin(), big.end());
        assert(same(v, big));
    }
}
