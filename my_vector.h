#pragma once

#include <algorithm>
#include <initializer_list>
#include <stdexcept>
#include <cstddef>
#include <string>
#include <iostream>

template <typename T>
class My_Vector
{
public:
    using value_type        = T;
    using size_type         = std::size_t;
    using reference         = value_type&;
    using const_reference    = const value_type&;

private:
    T* m_arr;
    size_type m_size;
    size_type m_capacity;

public:

    explicit My_Vector(size_type count, const T& value)
        : m_arr{new T[count]}
        , m_size{count}
        , m_capacity{count}
    {
        for (size_type i{}; i < count; ++i)
        {
            m_arr[i] = value;
        }
    }

    My_Vector(std::initializer_list<T> ilist)
        : m_arr{new T[ilist.size()]}
        , m_size{ilist.size()}
        , m_capacity{ilist.size()}
    {
        std::copy(ilist.begin(), ilist.end(), m_arr);
    }

    ~My_Vector() {
        delete[] m_arr;
    }

    My_Vector(const My_Vector& other)
        : m_arr{new T[other.m_capacity]}
        , m_size{other.m_size}
        , m_capacity{other.m_capacity} {
        for (size_type i{}; i < other.m_size; ++i) {
            m_arr[i] = other.m_arr[i];
        }
    }
    My_Vector(My_Vector&& other) noexcept
        : m_arr{other.m_arr}
        , m_size{other.m_size}
        , m_capacity{other.m_capacity} {
        other.m_arr = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;
    }

    My_Vector& operator=(const My_Vector& other) {
        if (&other == this)
            return *this;

        T* tmp = new T[other.m_capacity];
        try {
            std::copy(other.m_arr, other.m_arr + other.m_size, tmp);
        } catch (...) {
            delete[] tmp;
            throw;
        }

        delete[] m_arr;
        m_arr = tmp;
        m_size = other.m_size;
        m_capacity = other.m_capacity;
        return *this;
    }
    My_Vector& operator=(My_Vector&& other) noexcept {
        if (&other == this)
            return *this;

        delete[] m_arr;
        m_arr = other.m_arr;
        m_size = other.m_size;
        m_capacity = other.m_capacity;

        other.m_arr = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;

        return *this;
    }

    reference at(size_type pos) {
        if (pos >= m_size)
            throw std::out_of_range("My_Vector::at: index " + std::to_string(pos) + " out of range");
        return m_arr[pos];
    }
    const_reference at(size_type pos) const {
        if (pos >= m_size)
            throw std::out_of_range("My_Vector::at: index " + std::to_string(pos) + " out of range");
        return m_arr[pos];
    }
    size_type size() const { return m_size; }
    reference operator[](size_type pos) { return m_arr[pos]; }
    const_reference operator[](size_type pos) const { return m_arr[pos]; }
    void assign(size_type count, const T& value);
    void assign(std::initializer_list<T> ilist);
};

template <typename T>
void My_Vector<T>::assign(size_type count, const T& value) {
    if (count <= m_capacity) {
        for (size_type i{}; i < count; ++i)
            m_arr[i] = value;
    }
    else {
        T* new_arr = new T[count];
        try {
            for (size_type i{}; i < count; ++i)
                new_arr[i] = value;
        } catch (...) {
            delete[] new_arr;
            throw;
        }
        delete[] m_arr;
        m_arr = new_arr;
        m_capacity = count;
    }
    m_size = count;
}

template <typename T>
void My_Vector<T>::assign(std::initializer_list<T> ilist)
{
    size_type count{ilist.size()};
    if (ilist.size() <= m_capacity)
        std::copy(ilist.begin(), ilist.end(), m_arr);
    else {
        T* new_arr = new T[count];
        size_type i{};
        try {
            for (const T& x : ilist)
                new_arr[i++] = x;
        } catch (...) {
            delete[] new_arr;
            throw;
        }
        delete[] m_arr;
        m_arr = new_arr;
        m_capacity = count;
    }
    m_size = count;
}

/*
 * TODO
 *
 * 1. Small accessors (~20 min)
 *    - capacity(), empty(), data(), front(), back()
 *    - begin() / end() as raw pointers (range-for + <algorithm>)
 *
 * 2. Growth (~1 h)
 *    - reserve(n), push_back(const T&), push_back(T&&), pop_back(), clear(), resize(n)
 *    - Growth factor 2; handle capacity 0
 *    - Edge case: v.push_back(v[0]) during reallocation
 *      (reference into old buffer -> copy value before freeing)
 *
 * 3. Separate allocation from construction (~2 h)  <-- the important one
 *    - Raw memory via ::operator new / std::allocator<T> instead of new T[n]
 *    - Placement new (std::construct_at) / std::destroy_at, only on [0, size)
 *    - std::uninitialized_copy / uninitialized_fill in ctors
 *      (fixes leak when T's copy throws mid-construction)
 *    - std::move_if_noexcept during reallocation
 *    - Test with a type that has NO default ctor and counts ctor/dtor calls
 *      (every construction must have exactly one destruction)
 *
 * 4. emplace_back (~30 min)
 *    - Variadic template + std::forward, construct in place
 *
 * 5. Tests + ASan (~30 min)
 *    - Rerun everything under -fsanitize=address,undefined
 *
 * Stretch: benchmark push_back of 1M ints vs std::vector, with/without reserve
 */
