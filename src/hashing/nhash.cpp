//
// Created by dmytros on 11/3/26.
//

#include "nhash.h"

/**
 * @brief Computes the Neighborhood Hash (nHash) of an image.
 *
 * Every pixel is compared not with a global value (like aHash and mHash) and
 * not with a single neighbor (like dHash and vHash), but with the average of
 * its whole local neighborhood. A bit answers the question "is this spot
 * brighter than its surroundings?", so the hash describes local contrast
 * (blobs, spots, edges in all directions). Algorithm:
 *  1. The image is downscaled to 8x8 pixels (INTER_AREA interpolation).
 *  2. If needed, it is converted to grayscale.
 *  3. For each pixel, the mean brightness of its neighbors is computed
 *     (up to 8 neighbors in the 3x3 window, the pixel itself excluded;
 *     pixels on the border simply have fewer neighbors).
 *  4. If the pixel is brighter than or equal to the mean of its neighbors,
 *     the corresponding bit is 1, otherwise 0.
 *
 * Bits are numbered 0..63 in row-major order.
 *
 * Characteristics: very fast and simple. Because only relative brightness is
 * compared, it is unaffected by global brightness and contrast changes and
 * reacts to structure in every direction, not only horizontal or vertical.
 * Sensitive to rotation and mirroring.
 *
 * @param inputImg Input image (BGR, BGRA or grayscale).
 * @return 64-bit hash, or std::nullopt if the image is empty.
 *
 * @see calculateHammingDistance For comparing two hashes.
 */
std::optional<uint64_t> calculateNeighborhoodHash(const cv::Mat &inputImg) {
    if (inputImg.empty()) {
        return std::nullopt;
    }

    cv::Mat resizedImg, grayImg;

    cv::resize(inputImg, resizedImg, cv::Size(8, 8), 0, 0, cv::INTER_AREA);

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
            int sum = 0;
            int count = 0;

            for (int dr = -1; dr <= 1; dr++) {
                for (int dc = -1; dc <= 1; dc++) {
                    if (dr == 0 && dc == 0) {
                        continue;
                    }
                    int nr = r + dr;
                    int nc = c + dc;
                    if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) {
                        continue;
                    }
                    sum += grayImg.at<uchar>(nr, nc);
                    count++;
                }
            }

            if (grayImg.at<uchar>(r, c) * count >= sum) {
                hash |= (static_cast<uint64_t>(1) << bitIndex);
            }
            bitIndex++;
        }
    }

    return hash;
}
