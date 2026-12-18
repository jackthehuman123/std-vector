#include <cassert>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include "my_vector.hpp"

void test_general()
{
    My_Vector<int> v1(5, 1);
    My_Vector<int> v2{v1};
    My_Vector<int> v3{std::move(v1)};
}

void test_indexing()
{
    My_Vector<int> v1(5, 1);
    assert(v1[0] == 5);
}

void at_out_of_bound_test()
{
    My_Vector<int> v1(5, 1);
    try {
        std::cout << "5: " << v1.at(5) << '\n';
    } catch (const std::out_of_range& e) {
        std::cout << "PASS: " << e.what() << '\n';
    }
}

void ctor_init_list_test()
{
    My_Vector<int> v4{1, 2, 3};
    for (size_t i{}; i < v4.size(); ++i)
        std::cout << v4[i] << ' ';

    std::cout << '\n';
}

void assign_count_value_test()
{
    My_Vector<int> v1{1, 2, 3};
    // Continue
}

void test_front_back()
{
    My_Vector<int> v1{1, 2, 3};
    const My_Vector<int> v2{1, 2, 3};
    assert(v1.back() == 3);
    assert(v1.front() == 1);
    assert(v2.back() == 3);
    assert(v2.front() == 1);
}

void test_empty()
{
    My_Vector<int> v1{};
    assert(v1.empty());
    const My_Vector<int> v2{1};
    assert(!(v2.empty()));
}

void test_capacity()
{
    My_Vector<int> v{1,2,3,4,5};
    const My_Vector<int> v1{1,2,3,4,5};
    assert(v.capacity() == 5);
    assert(v1.capacity() == 5);
}

void test_data()
{
    My_Vector<int> v{1,2,3};
    assert(*(v.data()) == 1);
    v[2] = 4;
    assert(*(v.data() + 2) == 4);
    const My_Vector<int> v1{1};
    assert(*(v.data()) == 1);
    // int a = *(v1.data());
}

void test_begin_end()
{
    My_Vector<int> v{1,2,3,4,5,6,7};
    for (auto x : v)
        std::cout << x << ' ';
    std::cout << '\n';

    auto it = std::find(v.begin(), v.end(), 1);
    assert(it); // Found
    it = std::find(v.begin(), v.end(), 10);
    assert(it == v.end()); // Not found
}

void test_clear()
{
    My_Vector<int> v;
    v.clear();
    v = {1, 2, 3};
    v.clear();
    assert(v.size() == 0);
}

int main()
{
    test_clear();
}
