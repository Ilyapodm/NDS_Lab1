#pragma once

#include "student.hpp"
#include "serialization/serialization_utils.hpp"

#include <cmath>
#include <iomanip>
#include <ios>
#include <istream>
#include <limits>
#include <ostream>
#include <sstream>
#include <type_traits>
#include <utility>

// these operators work with string and file streams as well as console streams
inline std::ostream& operator<<(std::ostream& output, const Student& student) {
    if (student.id <= 0 || !std::isfinite(student.average_score)) {
        output.setstate(std::ios::failbit);
        return output;
    }

    // build the record separately to preserve the caller's precision and locale
    std::ostringstream record;
    record.exceptions(std::ios::badbit);
    record.imbue(output.getloc());
    record << student.id << ' ';
    serialization::write_value(record, student.first_name);
    record << ' ';
    serialization::write_value(record, student.last_name);
    record << ' ' << student.birth_year << ' '
           << std::setprecision(std::numeric_limits<double>::max_digits10)
           << student.average_score;
    if (!record) {
        output.setstate(std::ios::failbit);
        return output;
    }
    return output << record.str();
}

inline std::istream& operator>>(std::istream& input, Student& student) {
    // parse into a temporary so a malformed record leaves the destination intact
    Student parsed;
    // Format errors use expected internally; arbitrary user exceptions are not caught.
    // Stop at the first failed field and publish only a complete valid record.
    auto read_field = [&](auto& field) {
        using field_type = std::remove_cvref_t<decltype(field)>;
        auto value = serialization::read_value<field_type>(input);
        if (!value) {
            input.setstate(std::ios::failbit);
            return false;
        }
        field = std::move(*value);
        return true;
    };
    if (!read_field(parsed.id) || !read_field(parsed.first_name)
        || !read_field(parsed.last_name) || !read_field(parsed.birth_year)
        || !read_field(parsed.average_score)) {
        return input;
    }

    if (parsed.id <= 0) {
        input.setstate(std::ios::failbit);
        return input;
    }
    student = std::move(parsed);
    return input;
}
