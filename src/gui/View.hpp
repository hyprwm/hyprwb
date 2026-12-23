#pragma once

#include <cstdint>

// in the order of the switch
enum eView : uint8_t {
    VIEW_DAY = 0,
    VIEW_WEEK,
    VIEW_REMINDERS,
};
