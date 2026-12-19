#pragma once

#include <algorithm>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <cstddef>
#include <string>
#include <utility>
#include <cassert>
#include <limits>
#include <new>

template <typename T>
class My_Vector
{
public:
    using value_type        = T;
    using size_type         = std::size_t;
    using reference         = value_type&;
    using const_reference   = const value_type&;
    using iterator          = value_type*;
    using const_iterator    = const value_type*;

private:
    T* m_arr;
    size_type m_size;
    size_type m_capacity;

public:

    explicit My_Vector(size_type count, const T& value)
        : m_arr(nullptr)
        , m_size(count)
        , m_capacity(count)
    {
        void* raw = ::operator new(count * sizeof(T));
        // `count * sizeof(T)` can overflow for a huge `count`
        // check with `max_size()`, throw std::length_error if needed
        m_arr = static_cast<T*>(raw);
        size_type i{};
        try {
            for (; i < count; ++i) {
                new (m_arr + i) T(value);
            }
        } catch (...) {
            for (size_type j{i}; j > 0; --j)
                m_arr[j - 1].~T();
            ::operator delete(raw);
            throw;
        }
    }

    My_Vector() noexcept
        : m_arr(nullptr), m_size(0), m_capacity(0)
    {}

    My_Vector(std::initializer_list<T> ilist)
        : m_arr(nullptr)
        , m_size(ilist.size())
        , m_capacity(ilist.size())
    {
        void* raw = ::operator new(ilist.size() * sizeof(T));
        m_arr = static_cast<T*>(raw);
        size_type i{};
        try {
            for (; i < m_size; ++i)
                new (m_arr + i) T(*(ilist.begin() + i));
        } catch (...) {
            for (size_type j{i}; j > 0; --j)
                m_arr[j - 1].~T();
            ::operator delete(raw);
            throw;
        }
    }

    My_Vector(const My_Vector& other)
        : m_arr(nullptr)
        , m_size(other.m_size)
        , m_capacity(other.m_capacity)
    {
        void* raw = ::operator new(other.m_capacity * sizeof(T));
        m_arr = static_cast<T*>(raw);
        size_type i{};
        try {
            for (; i < other.m_size; ++i) {
                new (m_arr + i) T(*(other.m_arr + i));
            }
        } catch (...) {
            for (size_type j{i}; j > 0; --j)
                m_arr[j - 1].~T();
            ::operator delete(raw);
            throw;
        }

    }

    My_Vector(My_Vector&& other) noexcept
        : m_arr(other.m_arr)
        , m_size(other.m_size)
        , m_capacity(other.m_capacity)
    {
        other.m_arr = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;
    }

    ~My_Vector() {
        for (size_type i{m_size}; i > 0; --i)
            m_arr[i - 1].~T();
        ::operator delete(m_arr);
    }

    My_Vector& operator=(const My_Vector& other) {
        if (&other == this)
            return *this;

        void* raw = ::operator new(other.m_capacity * sizeof(T));
        T* tmp = static_cast<T*>(raw);
        size_type i{};

        try {
            for (; i < other.m_size; ++i)
                new (tmp + i) T(*(other.m_arr + i));
        } catch (...) {
            for (size_type j{i}; j > 0; --j)
                tmp[j - 1].~T();
            ::operator delete(raw);
            throw;
        }

        for (size_type l{}; l < m_size; ++l)
            m_arr[l].~T();
        ::operator delete(m_arr);

        m_arr = tmp;
        m_size = other.m_size;
        m_capacity = other.m_capacity;
        return *this;
    }

    My_Vector& operator=(My_Vector&& other) noexcept {
        if (&other == this)
            return *this;

        for (size_type i{}; i < m_size; ++i)
            m_arr[i].~T();
        ::operator delete(m_arr);

        m_arr = other.m_arr;
        m_size = other.m_size;
        m_capacity = other.m_capacity;

        other.m_arr = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;

        return *this;
    }

    constexpr T* data() noexcept { return m_arr; };
    constexpr const T* data() const noexcept { return m_arr; }

    constexpr reference at(size_type pos) {
        if (pos >= m_size)
            throw std::out_of_range("My_Vector::at: index " + std::to_string(pos) + " out of range");
        return m_arr[pos];
    }
    constexpr const_reference at(size_type pos) const {
        if (pos >= m_size)
            throw std::out_of_range("My_Vector::at: index " + std::to_string(pos) + " out of range");
        return m_arr[pos];
    }

    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type capacity() const { return m_capacity; }

    constexpr reference operator[](size_type pos) { return m_arr[pos]; }
    constexpr const_reference operator[](size_type pos) const { return m_arr[pos]; }

    constexpr reference front() { return m_arr[0]; };
    constexpr const_reference front() const { return m_arr[0]; }

    reference back() { return m_arr[m_size - 1]; }
    const_reference back() const { return m_arr[m_size - 1]; }

    void assign(size_type count, const T& value);
    void assign(std::initializer_list<T> ilist);

    template <std::input_iterator InputIt> // Input iterator
    void assign(InputIt first, InputIt last);

    bool empty() const { return (m_size == 0);}

    iterator begin() noexcept { return m_arr; }
    iterator end()   noexcept { return m_arr + m_size; }

    const_iterator begin() const noexcept { return m_arr; }
    const_iterator end()   const noexcept { return m_arr + m_size; }

    constexpr void reserve(size_type new_cap);

    constexpr void push_back( const T& value );
    constexpr void push_back( T&& value );

    constexpr void pop_back();

    constexpr void clear() noexcept;

    constexpr void resize( size_type count );
    constexpr void resize( size_type count, const value_type& value );

    constexpr size_type max_size() const noexcept {
        return static_cast<size_type>(std::numeric_limits<std::ptrdiff_t>::max()) / sizeof(T);
    }

    template <class... Args>
    constexpr reference emplace_back( Args&&... args);
};

template <typename T>
void My_Vector<T>::assign(size_type count, const T& value) {
    if (count <= m_capacity) {
        size_type live = std::min(count, m_size);

        // Assign the anyways valid slots
        for (size_type i{}; i < live; ++i)
            m_arr[i] = value;

        if (count > m_size) {
            // Try to build the remaining new slots
            size_type i{m_size};
            try {
                for (; i < count; ++i)
                    new (m_arr + i) T(value);
            } catch (...) {
                for (size_type j{i}; j > m_size; --j)
                    m_arr[j - 1].~T();
                throw;
            }
        }
        else {
            for (size_type i{m_size}; i > count; --i)
                m_arr[i - 1].~T();
        }
    }
    else {
        void* raw = ::operator new(count * sizeof(T));
        T* new_arr = static_cast<T*>(raw);
        size_type i{};
        try {
            for (; i < count; ++i)
                new (new_arr + i) T(value);
        } catch (...) {
            for (size_type j{i}; j > 0; --j)
                new_arr[j - 1].~T();
            ::operator delete(raw);
            throw;
        }

        for (size_type l{}; l < m_size; ++l)
            m_arr[l].~T();
        ::operator delete(m_arr);
        m_arr = new_arr;
        m_capacity = count;
    }
    m_size = count;
}

template <typename T>
void My_Vector<T>::assign(std::initializer_list<T> ilist) {
    size_type count{ilist.size()};

    if (count <= m_capacity) {
        size_type live = std::min(m_size, count);

        for (size_type i{}; i < live; ++i)
            m_arr[i] = *(ilist.begin() + i);

        if (count > m_size) {
            size_type i{m_size};
            try {
                for (; i < count; ++i)
                    new (m_arr + i) T(*(ilist.begin() + i));
            } catch (...) {
                for (size_type j{i}; j > m_size; --j)
                    m_arr[j - 1].~T();
                throw;
            }
        } else {
            for (size_type i{m_size}; i > count; --i)
                m_arr[i - 1].~T();
        }
    }
    else {
        void* raw = ::operator new(count * sizeof(T));
        T* new_arr = static_cast<T*>(raw);
        size_type i{};
        try {
            for (const T& x : ilist) {
                new (new_arr + i) T(x);
                i++;
            }
        } catch (...) {
            for (size_type j{i}; j > 0; --j)
                new_arr[j - 1].~T();
            ::operator delete (raw);
            throw;
        }
        for (size_type l{}; l < m_size; ++l)
            m_arr[l].~T();
        ::operator delete(m_arr);
        m_arr = new_arr;
        m_capacity = count;
    }
    m_size = count;
}

// Implement after push_back
// template <typename T>
// template <std::input_iterator InputIt>
// void My_Vector<T>::assign([[ maybe_unused ]] InputIt first, [[ maybe_unused ]] InputIt last) {
// }

template <typename T>
constexpr void My_Vector<T>::reserve(size_type new_cap) {
    if (new_cap > m_capacity) {
        void* raw = ::operator new(new_cap * sizeof(T));
        T* new_arr = static_cast<T*>(raw);
        size_type i{};
        try {
            for (; i < m_size; ++i)
                new (new_arr + i) T(std::move_if_noexcept(m_arr[i]));
                // If type T is uncopyable or move constructor of type T is noexcept, move, else copy.
        } catch (...) {
            for (size_type j{i}; j > 0; --j)
                new_arr[j - 1].~T();
            ::operator delete(raw);
            throw;
        }

        for (size_type l{}; l < m_size; ++l)
            m_arr[l].~T();
        ::operator delete(m_arr);
        m_arr = new_arr;
        m_capacity = new_cap;
    }
}

template <typename T>
constexpr void My_Vector<T>::push_back( const T& value ) {
    if (m_capacity == 0)
        reserve(1);
    if (m_size == m_capacity) {
        T tmp = value;
        reserve(m_capacity * 2);
        new (m_arr + m_size) T(tmp);
    }
    else
        new (m_arr + m_size) T(value);
    m_size++;
}

template <typename T>
constexpr void My_Vector<T>::push_back( T&& value ) {
    if (m_capacity == 0)
        reserve(1);
    if (m_size == m_capacity) {
        T tmp = std::move(value);
        reserve(m_capacity * 2);
        new (m_arr+m_size) T(std::move(tmp));
    }
    else
        new (m_arr+m_size) T(std::move(value));
    m_size++;
}

template <typename T>
constexpr void My_Vector<T>::pop_back() {
    assert(m_size > 0); // empty() should throw
    m_arr[m_size - 1].~T();
    m_size--;
}

template <typename T>
constexpr void My_Vector<T>::clear() noexcept {
    for (size_type i{m_size}; i > 0; --i)
        m_arr[i - 1].~T();
    m_size = 0;
}

template <typename T>
constexpr void My_Vector<T>::resize( size_type count ) {
    if ( count > m_capacity ) {
        if (m_capacity * 2 > count)
            reserve(m_capacity * 2);
        else
            reserve(count);
    }
    if ( count > m_size ) {
        size_type c{};
        try {
            for (size_type i{m_size}; i < count; ++i) {
                new (m_arr + i) T();
                ++c;
            }
        } catch (...) {
            for (size_type j{m_size + c}; j > m_size; --j)
                m_arr[j - 1].~T();
            throw;
        }
    }
    else if ( count < m_size )
        for (size_type i{m_size}; i > count; --i)
            m_arr[i - 1].~T();
    m_size = count;
}

// template <typename T>
// constexpr void My_Vector<T>::resize( size_type count, const value_type& value) {

// }

// NOTES:
// std::construct_at / std:allocator<T> support constexpr

/*
 * TODO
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
