//
// Created by dmytros on 11/3/26.
//

#include "vhash.h"

/**
 * @brief Computes the Vertical Difference Hash (vHash) of an image.
 *
 * The vertical counterpart of dHash: it encodes the direction of brightness
 * change between vertically adjacent pixels (the vertical gradient).
 * Algorithm:
 *  1. The image is downscaled to 8x9 pixels (8 columns, 9 rows)
 *     using INTER_AREA interpolation.
 *  2. If needed, it is converted to grayscale.
 *  3. In each of the 8 columns, 8 pairs of vertically adjacent pixels are
 *     compared: if the upper pixel is brighter than the lower one
 *     (upper > lower), the bit is 1, otherwise 0. This yields 8 x 8 = 64 bits.
 *
 * Bits are numbered 0..63 in row-major order.
 *
 * Characteristics: as fast as dHash and equally insensitive to global
 * brightness and contrast changes. It captures horizontal edges and
 * structures that dHash sees poorly, so the two hashes complement each other.
 * Sensitive to rotation and vertical flipping.
 *
 * @param inputImg Input image (BGR, BGRA or grayscale).
 * @return 64-bit hash, or std::nullopt if the image is empty.
 *
 * @see calculateHammingDistance For comparing two hashes.
 */
std::optional<uint64_t> calculateVerticalDifferenceHash(const cv::Mat &inputImg) {
    if (inputImg.empty()) {
        return std::nullopt;
    }

    cv::Mat resizedImg, grayImg;

    cv::resize(inputImg, resizedImg, cv::Size(8, 9), 0, 0, cv::INTER_AREA);

    if (resizedImg.channels() == 3) {
        cv::cvtColor(resizedImg, grayImg, cv::COLOR_BGR2GRAY);
    } else if (resizedImg.channels() == 4) {
        cv::cvtColor(resizedImg, grayImg, cv::COLOR_BGRA2GRAY);
    } else {
        grayImg = resizedImg;
    }

    uint64_t hash = 0;
    int bitIndex = 0;

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            uchar upper = grayImg.at<uchar>(r, c);
            uchar lower = grayImg.at<uchar>(r + 1, c);

            if (upper > lower) {
                hash |= (static_cast<uint64_t>(1) << bitIndex);
            }
            bitIndex++;
        }
    }

    return hash;
}