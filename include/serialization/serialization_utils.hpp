#pragma once

#include "deserialize_error.hpp"

#include <cctype>
#include <cmath>
#include <concepts>
#include <expected>
#include <iomanip>
#include <istream>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace serialization {

template <typename T>
concept Writable = requires(std::ostream& output, const T& value) { output << value; };

template <typename T>
concept Readable = std::is_default_constructible_v<T>
    && (std::is_move_constructible_v<T> || std::is_copy_constructible_v<T>)
    && requires(std::istream& input, T& value) { input >> value; };

inline std::size_t position(std::istream& input) {
    // Unlike tellg(), querying the buffer still works after formatted input sets failbit.
    const auto offset = input.rdbuf()->pubseekoff(0, std::ios::cur, std::ios::in);
    return offset == std::streampos(-1) ? 0 : static_cast<std::size_t>(offset);
}

inline void skip_space(std::istream& input) {
    if (!input.eof()) {
        input >> std::ws;
    }
}

inline std::expected<void, DeserializeError> check_value_end(std::istream& input) {
    if (!input.eof()) {
        const int next = input.peek();
        if (next != std::char_traits<char>::eof()
            && !std::isspace(static_cast<unsigned char>(next))) {
            return std::unexpected(DeserializeError{
                DeserializeErrorCode::invalid_value, position(input)});
        }
    }
    return {};
}

inline std::expected<void, DeserializeError> check_input_end(std::istream& input) {
    skip_space(input);
    if (!input.eof() && input.peek() != std::char_traits<char>::eof()) {
        return std::unexpected(DeserializeError{
            DeserializeErrorCode::trailing_data, position(input)});
    }
    return {};
}

inline std::expected<std::string, DeserializeError> read_token(std::istream& input) {
    skip_space(input);
    const auto start = position(input);
    std::string token;
    if (!(input >> token)) {
        return std::unexpected(DeserializeError{DeserializeErrorCode::unexpected_end, start});
    }
    return token;
}

template <Writable T>
void write_value(std::ostream& output, const T& value) {
    if constexpr (std::is_floating_point_v<T>) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("non-finite value");
        }
        output << std::setprecision(std::numeric_limits<T>::max_digits10);
    }
    if constexpr (std::is_same_v<T, std::string>) {
        // Write directly to the checked stream: std::quoted may use an internal
        // stream with a different exception mask and silently lose an allocation error.
        output.put('"');
        for (char c : value) {
            if (c == '"' || c == '\\') {
                output.put('\\');
            }
            output.put(c);
        }
        output.put('"');
    } else {
        output << value;
    }
    if (!output) {
        throw std::invalid_argument("failed to write value");
    }
}

template <Readable T>
std::expected<T, DeserializeError> read_value(std::istream& input) {
    skip_space(input);
    const auto start = position(input);
    if (input.peek() == std::char_traits<char>::eof()) {
        return std::unexpected(DeserializeError{DeserializeErrorCode::unexpected_end, start});
    }

    T value{};
    if constexpr (std::is_same_v<T, std::string>) {
        if (input.peek() != '"' || !(input >> std::quoted(value))) {
            return std::unexpected(DeserializeError{DeserializeErrorCode::invalid_value, start});
        }
    } else if (!(input >> value)) {
        return std::unexpected(DeserializeError{DeserializeErrorCode::invalid_value, start});
    }
    if constexpr (std::is_floating_point_v<T>) {
        if (!std::isfinite(value)) {
            return std::unexpected(DeserializeError{DeserializeErrorCode::invalid_value, start});
        }
    }
    if (auto end = check_value_end(input); !end) {
        return std::unexpected(end.error());
    }

    // Explicitly deleted moves must not prevent deserializing copy-only values.
    return std::expected<T, DeserializeError>(std::in_place, std::move_if_noexcept(value));
}

}  // namespace serialization
