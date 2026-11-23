//
// Created by dmytros on 10/18/26.
//

#include <algorithm>
#include <cstring>
#include <vector>

#include "mhash.h"

#include "../funcs/to_hex_string.h"

/**
 * @brief Computes the Median Hash (mHash) perceptual hash of an 8x8 image.
 *
 * A variation of aHash that uses the median brightness as the threshold
 * instead of the arithmetic mean. Algorithm:
 *  1. The 64 pixels of the input image are copied.
 *  2. The median (element at index 32) is found with std::nth_element,
 *     in linear time and without a full sort.
 *  3. Each pixel is compared with the median: if its brightness is >= the
 *     median, the corresponding bit is 1, otherwise 0.
 *
 * Bits are numbered 0..63 in row-major order. Because of the median,
 * roughly half of the bits are always 1, so the hash is balanced.
 *
 * Characteristics: more robust than aHash against outliers (very bright or
 * dark spots, watermarks) that strongly shift the mean but not the median.
 *
 * @note This function does NOT resize or convert color: it expects an
 *       already prepared 8x8 CV_8UC1 image (contiguous in memory).
 *       Preparation (resize + grayscale) is the caller's responsibility.
 *
 * @param grayImg8x8 8x8 grayscale image (CV_8UC1).
 * @return 64-bit hash.
 *
 * @see calculateHammingDistance For comparing two hashes.
 */
std::optional<uint64_t> calculateMedianHash(const cv::Mat &grayImg8x8) {
    std::vector<uchar> pixels(64);
    std::memcpy(pixels.data(), grayImg8x8.data, 64);

    auto medianPtr = pixels.begin() + 32;
    std::nth_element(pixels.begin(), medianPtr, pixels.end());
    uchar medianValue = *medianPtr;

    uint64_t hash = 0;
    int bitIndex = 0;

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (grayImg8x8.at<uchar>(r, c) >= medianValue) {
                hash |= (static_cast<uint64_t>(1) << bitIndex);
            }
            bitIndex++;
        }
    }

    return hash;
}
