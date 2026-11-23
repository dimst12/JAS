//
// Created by dmytros on 10/18/26.
//

#include "dhash.h"

#include "../funcs/to_hex_string.h"

/**
 * @brief Computes the Difference Hash (dHash) perceptual hash of an image.
 *
 * Instead of absolute brightness, this hash encodes the direction of
 * brightness change between neighboring pixels (the horizontal gradient).
 * Algorithm:
 *  1. The image is downscaled to 9x8 pixels (9 columns, 8 rows)
 *     using INTER_AREA interpolation.
 *  2. If needed, it is converted to grayscale.
 *  3. In each of the 8 rows, 8 pairs of adjacent pixels are compared:
 *     if the left pixel is brighter than the right one (left > right),
 *     the bit is 1, otherwise 0. This yields 8 x 8 = 64 bits.
 *
 * Bits are numbered 0..63 in row-major order.
 *
 * Characteristics: as fast as aHash but usually more accurate, since it
 * reacts to structure (edges, gradients) and is almost unaffected by global
 * brightness and contrast changes. Sensitive to rotation and mirroring.
 *
 * @param inputImg Input image (BGR or grayscale).
 * @return 64-bit hash, or std::nullopt if the image is empty.
 *
 * @see calculateHammingDistance For comparing two hashes.
 */
std::optional<uint64_t> calculateDifferenceHash(const cv::Mat &inputImg) {
    if (inputImg.empty()) {
        return std::nullopt;
    }

    cv::Mat resizedImg, grayImg;

    cv::resize(inputImg, resizedImg, cv::Size(9, 8), 0, 0, cv::INTER_AREA);

    if (resizedImg.channels() == 3) {
        cv::cvtColor(resizedImg, grayImg, cv::COLOR_BGR2GRAY);
    } else {
        grayImg = resizedImg;
    }

    uint64_t hash = 0;
    int bitIndex = 0;

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            uchar left = grayImg.at<uchar>(r, c);
            uchar right = grayImg.at<uchar>(r, c + 1);

            if (left > right) {
                hash |= (static_cast<uint64_t>(1) << bitIndex);
            }
            bitIndex++;
        }
    }

    return hash;
}
