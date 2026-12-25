#pragma once

#include <iostream>
#include <stdexcept>
#include <string_view>

inline int failures = 0;

inline void check(bool passed, std::string_view description) {
    if (!passed) {
        std::cerr << "FAILED: " << description << '\n';
        ++failures;
    }
}

template <typename Action>
bool isRejected(Action action) {
    try {
        action();
        return false;
    } catch (const std::invalid_argument&) {
        return true;
    }
}

inline int finish() {
    if (failures == 0) {
        std::cout << "All tests passed\n";
    }
    return failures == 0 ? 0 : 1;
}
