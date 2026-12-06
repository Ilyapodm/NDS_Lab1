#pragma once

#include <cstddef>
#include <string_view>

namespace serialization {

enum class DeserializeErrorCode {
    unexpected_end, unsupported_version, invalid_marker, invalid_value,
    trailing_data, invalid_order, invalid_balance, depth_limit
};

struct DeserializeError {
    DeserializeErrorCode code;
    std::size_t position;  // Zero-based byte offset in the input text.

    std::string_view message() const noexcept {
        switch (code) {
        case DeserializeErrorCode::unexpected_end: return "unexpected end of input";
        case DeserializeErrorCode::unsupported_version: return "unsupported format version";
        case DeserializeErrorCode::invalid_marker: return "expected N or #";
        case DeserializeErrorCode::invalid_value: return "invalid value";
        case DeserializeErrorCode::trailing_data: return "unexpected trailing data";
        case DeserializeErrorCode::invalid_order: return "invalid key order or duplicate key";
        case DeserializeErrorCode::invalid_balance: return "invalid AVL balance";
        case DeserializeErrorCode::depth_limit: return "tree depth limit exceeded";
        }
        return "unknown deserialization error";
    }

    bool operator==(const DeserializeError&) const = default;
};

}  // namespace serialization
