#include "Time.hpp"

#include <algorithm>

using namespace std::chrono;

SNow SNow::current() {
    return SNow{
        .steady = floor<seconds>(steady_clock::now()),
        .wall   = floor<seconds>(system_clock::now()),
    };
}

seconds SNow::suspendedSince(const SNow& before) const {
    // the wall clock going back, e.g. set by hand, isn't a suspend
    return std::max(seconds{0}, (wall - before.wall) - (steady - before.steady));
}
