//
// Created by dmytros on 10/18/26.
//

#include "ahash.h"

#include "../funcs/to_hex_string.h"

/**
 * @brief Computes the Average Hash (aHash) perceptual hash of an image.
 *
 * The simplest of the perceptual hashes. Algorithm:
 *  1. The image is downscaled to 8x8 pixels (INTER_AREA interpolation),
 *     which discards fine detail and keeps the overall brightness structure.
 *  2. If the image is in color (3 channels), it is converted to grayscale.
 *  3. The mean brightness of all 64 pixels is computed.
 *  4. Each pixel is compared with the mean: if its brightness is >= the mean,
 *     the corresponding hash bit is set to 1, otherwise it stays 0.
 *
 * Bits are assigned indices 0..63 in row-major order
 * (left to right, top to bottom).
 *
 * Characteristics: very fast, robust to scaling, format changes and mild
 * compression. Less robust to contrast and gamma changes (they shift the
 * mean) and to geometric transforms (rotation, cropping).
 *
 * @param inputImg Input image (BGR or grayscale).
 * @return 64-bit hash, or std::nullopt if the image is empty.
 *
 * @see calculateHammingDistance For comparing two hashes.
 */
std::optional<uint64_t> calculateAverageHash(const cv::Mat &inputImg) {
    if (inputImg.empty()) {
        return std::nullopt;
    }

    cv::Mat resizedImg, grayImg;

    cv::resize(inputImg, resizedImg, cv::Size(8, 8), 0, 0, cv::INTER_AREA);

    if (resizedImg.channels() == 3) {
        cv::cvtColor(resizedImg, grayImg, cv::COLOR_BGR2GRAY);
    } else {
        grayImg = resizedImg;
    }

    cv::Scalar meanScalar = cv::mean(grayImg);
    double meanValue = meanScalar[0];

    uint64_t hash = 0;
    int bitIndex = 0;

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (grayImg.at<uchar>(r, c) >= meanValue) {
                hash |= (static_cast<uint64_t>(1) << bitIndex);
            }
            bitIndex++;
        }
    }

    return hash;
}
