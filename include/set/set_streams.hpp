#pragma once

#include "set.hpp"

#include <ostream>

template <serialization::Writable T>
std::ostream& operator<<(std::ostream& output, const Set<T>& set) {
    output << '{';
    bool first = true;
    set.for_each([&](const T& value) {
        if (!first) {
            output << ", ";
        }
        output << value;
        first = false;
    });
    return output << '}';
}
