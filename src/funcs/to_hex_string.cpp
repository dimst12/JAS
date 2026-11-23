//
// Created by dmytros on 10/18/26.
//

#include "to_hex_string.h"

#include <charconv>
#include <iomanip>
#include <sstream>

/**
 * @brief Converts a 64-bit hash to a fixed-length hex string.
 * @param hash The hash.
 * @return A 16-character string (lowercase, zero-padded on the left).
 */
std::string toHexString(uint64_t hash) {
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(16) << std::hex << hash;
    return oss.str();
}

/**
 * @brief Parses a hex string into a 64-bit hash.
 * @param str A string of 1-16 hex characters (no "0x" prefix).
 * @return The hash value, or std::nullopt if the string is empty,
 *         too long, or contains invalid characters.
 */
std::optional<uint64_t> parseHexString(const std::string &str) {
    if (str.empty() || str.size() > 16) {
        return std::nullopt;
    }

    uint64_t value = 0;
    const char* begin = str.data();
    const char* end = begin + str.size();

    auto [ptr, ec] = std::from_chars(begin, end, value, 16);
    if (ec != std::errc() || ptr != end) {
        return std::nullopt;
    }
    return value;
}
