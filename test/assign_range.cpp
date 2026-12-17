#include <algorithm>
#include <cassert>
#include <vector>
#include <list>

int main()
{
    const auto source = std::list<int>{2, 7, 1};
    auto destination = std::vector<int>{3, 1, 4};

    destination.assign_range(source);
}
