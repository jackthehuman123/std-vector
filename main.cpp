#include <cstddef>
#include <iostream>
#include <stdexcept>
#include "my_vector.h"

void general_test()
{
    My_Vector<int> v1(5, 1);
    My_Vector<int> v2{v1};
    My_Vector<int> v3{std::move(v1)};
}

void indexing_test()
{
    My_Vector<int> v1(5, 1);
    std::cout << "0: " << v1[0] << '\n';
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

}

int main()
{

}
