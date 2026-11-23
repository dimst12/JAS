//
// Created by dmytros on 11/3/26.
//

#include <algorithm>
#include <vector>

#include "phash.h"

/**
 * @brief Computes the Perceptual Hash (pHash) of an image using the DCT (Discrete Cosine Transform).
 *
 * Works in the frequency domain instead of comparing raw pixels, which makes
 * it more robust than aHash/dHash. Algorithm:
 *  1. The image is downscaled to 32x32 pixels (INTER_AREA interpolation).
 *  2. If needed, it is converted to grayscale and to float (CV_32F).
 *  3. The 2D Discrete Cosine Transform (cv::dct) is applied.
 *  4. The top-left 8x8 block of coefficients (the lowest frequencies, which
 *     carry the overall structure of the image) is kept.
 *  5. The median of these coefficients is found with std::nth_element.
 *     The DC component (index 0, the average brightness) is excluded from
 *     the median because it is much larger than the rest.
 *  6. Each coefficient is compared with the median: if it is >= the median,
 *     the corresponding bit is 1, otherwise 0.
 *
 * Bits are numbered 0..63 in row-major order of the 8x8 block.
 *
 * Characteristics: robust to scaling, compression, blur, gamma and contrast
 * changes and small color shifts. Slower than aHash/dHash because of the DCT,
 * but still cheap on a 32x32 image. Sensitive to rotation and mirroring.
 *
 * @param inputImg Input image (BGR, BGRA or grayscale).
 * @return 64-bit hash, or std::nullopt if the image is empty.
 *
 * @see calculateHammingDistance For comparing two hashes.
 */
std::optional<uint64_t> calculatePerceptualHash(const cv::Mat &inputImg) {
    if (inputImg.empty()) {
        return std::nullopt;
    }

    constexpr int kSize = 32;
    constexpr int kBlock = 8;

    cv::Mat resizedImg, grayImg, floatImg, dctImg;

    cv::resize(inputImg, resizedImg, cv::Size(kSize, kSize), 0, 0, cv::INTER_AREA);

    if (resizedImg.channels() == 3) {
        cv::cvtColor(resizedImg, grayImg, cv::COLOR_BGR2GRAY);
    } else if (resizedImg.channels() == 4) {
        cv::cvtColor(resizedImg, grayImg, cv::COLOR_BGRA2GRAY);
    } else {
        grayImg = resizedImg;
    }

    grayImg.convertTo(floatImg, CV_32F);
    cv::dct(floatImg, dctImg);

    std::vector<float> coeffs;
    coeffs.reserve(kBlock * kBlock);
    for (int r = 0; r < kBlock; r++) {
        for (int c = 0; c < kBlock; c++) {
            coeffs.push_back(dctImg.at<float>(r, c));
        }
    }

    std::vector<float> acCoeffs(coeffs.begin() + 1, coeffs.end());
    auto medianPtr = acCoeffs.begin() + acCoeffs.size() / 2;
    std::nth_element(acCoeffs.begin(), medianPtr, acCoeffs.end());
    float medianValue = *medianPtr;

    uint64_t hash = 0;
    int bitIndex = 0;

    for (float coeff : coeffs) {
        if (coeff >= medianValue) {
            hash |= (static_cast<uint64_t>(1) << bitIndex);
        }
        bitIndex++;
    }

    return hash;
}
