//
// Created by dmytros on 10/17/26.
//

#include <bit>
#include <cstdint>

#include "hamming.h"

#include "to_hex_string.h"

/**
 * @brief Computes the Hamming distance between two hashes.
 *
 * This is the number of differing bits (popcount of the XOR). The smaller
 * the distance, the more similar the images. Overloads are available for
 * uint64_t, hex strings and std::optional<uint64_t>.
 *
 * @return A distance in 0..64, or -1 if either hash is invalid
 *         (for the string and optional overloads).
 */
int calculateHammingDistance(uint64_t hash1, uint64_t hash2) {
    return std::popcount(hash1 ^ hash2);
}

int calculateHammingDistance(const std::string& hashStr1, const std::string& hashStr2) {
    auto h1 = parseHexString(hashStr1);
    auto h2 = parseHexString(hashStr2);
    if (!h1 || !h2) {
        return -1;
    }
    return calculateHammingDistance(*h1, *h2);
}

int calculateHammingDistance(const std::optional<uint64_t>& hash1, const std::optional<uint64_t>& hash2) {
    if (!hash1 || !hash2) {
        return -1;
    }
    return calculateHammingDistance(*hash1, *hash2);
}
