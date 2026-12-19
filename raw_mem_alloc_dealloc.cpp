#include <new>      // ::operator new, placement new
#include <string>
#include <iostream>

int main() {
    // 1. ALLOCATE: raw bytes, no objects exist yet
    void* raw = ::operator new(3 * sizeof(std::string));
    std::string* p = static_cast<std::string*>(raw);   // typed view of the bytes

    // 2. CONSTRUCT: build objects in specific slots (placement new)
    new (p + 0) std::string("hello");
    new (p + 1) std::string("world");
    // p[2] is still raw memory: don't read it, assign to it, or destroy it

    std::cout << p[0] << ' ' << p[1] << '\n';

    // 3. DESTROY: end each live object's lifetime (memory stays allocated)
    p[1].~basic_string();   // or: std::destroy_at(p + 1);
    p[0].~basic_string();

    // 4. DEALLOCATE: give the whole block back, once, using the original pointer
    ::operator delete(raw);
}
