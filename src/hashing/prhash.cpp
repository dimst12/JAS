//
// Created by dmytros on 11/3/26.
//

#include "prhash.h"

/**
 * @brief Computes the Projection Hash (prHash) of an image.
 *
 * Instead of an 8x8 grid of pixels, this hash describes the image by its
 * brightness profiles along the rows and along the columns.
 * Algorithm:
 *  1. The image is downscaled to 32x32 pixels (INTER_AREA interpolation).
 *  2. If needed, it is converted to grayscale.
 *  3. The mean brightness of each of the 32 rows and of each of the 32
 *     columns is computed (the row and column projections).
 *  4. The mean brightness of the whole image is computed.
 *  5. Each projection value is compared with the overall mean: if it is
 *     >= the mean, the corresponding bit is 1, otherwise 0.
 *
 * Bits 0..31 describe the rows (top to bottom), bits 32..63 describe the
 * columns (left to right).
 *
 * Characteristics: very fast (a single pass over 1024 pixels), robust to
 * scaling, compression and noise because every bit is an average over a
 * whole row or column. Less detailed than aHash/dHash for local structure,
 * but good at capturing the overall layout of light and dark areas.
 * Sensitive to rotation and mirroring.
 *
 * @param inputImg Input image (BGR, BGRA or grayscale).
 * @return 64-bit hash, or std::nullopt if the image is empty.
 *
 * @see calculateHammingDistance For comparing two hashes.
 */
std::optional<uint64_t> calculateProjectionHash(const cv::Mat &inputImg) {
    if (inputImg.empty()) {
        return std::nullopt;
    }

    constexpr int kSize = 32;  // side of the downscaled image

    cv::Mat resizedImg, grayImg;

    cv::resize(inputImg, resizedImg, cv::Size(kSize, kSize), 0, 0, cv::INTER_AREA);

    if (resizedImg.channels() == 3) {
        cv::cvtColor(resizedImg, grayImg, cv::COLOR_BGR2GRAY);
    } else if (resizedImg.channels() == 4) {
        cv::cvtColor(resizedImg, grayImg, cv::COLOR_BGRA2GRAY);
    } else {
        grayImg = resizedImg;
    }

    cv::Scalar meanScalar = cv::mean(grayImg);
    double meanValue = meanScalar[0];

    uint64_t hash = 0;

    for (int r = 0; r < kSize; r++) {
        double rowMean = cv::mean(grayImg.row(r))[0];
        if (rowMean >= meanValue) {
            hash |= (static_cast<uint64_t>(1) << r);
        }
    }

    for (int c = 0; c < kSize; c++) {
        double colMean = cv::mean(grayImg.col(c))[0];
        if (colMean >= meanValue) {
            hash |= (static_cast<uint64_t>(1) << (kSize + c));
        }
    }

    return hash;
}
