//
// Created by dmytros on 11/4/26.
//

#include "change_detector.h"

#include <algorithm>
#include <bitset>

#include <opencv2/imgproc.hpp>

#include "../hashing/ahash.h"
#include "../hashing/dhash.h"
#include "../hashing/mhash.h"
#include "../hashing/nhash.h"
#include "../hashing/phash.h"
#include "../hashing/prhash.h"
#include "../hashing/vhash.h"

namespace {

/**
 * @brief Hamming distance between two 64-bit hashes.
 * @param a First hash.
 * @param b Second hash.
 * @return Number of differing bits (0..64).
 */
int hammingDistance(uint64_t a, uint64_t b) {
    return static_cast<int>(std::bitset<64>(a ^ b).count());
}

/**
 * @brief Calls the selected hash function on an image.
 * @param algorithm Which hash to compute.
 * @param img Image or region of a frame (BGR or grayscale).
 * @return 64-bit hash, or std::nullopt if the image is empty.
 */
std::optional<uint64_t> hashImage(HashAlgorithm algorithm, const cv::Mat &img) {
    switch (algorithm) {
        case HashAlgorithm::Average:
            return calculateAverageHash(img);
        case HashAlgorithm::Difference:
            return calculateDifferenceHash(img);
        case HashAlgorithm::Median: {
            // calculateMedianHash expects an already prepared 8x8 CV_8UC1 image
            if (img.empty()) {
                return std::nullopt;
            }
            cv::Mat small, gray;
            cv::resize(img, small, cv::Size(8, 8), 0, 0, cv::INTER_AREA);
            if (small.channels() == 3) {
                cv::cvtColor(small, gray, cv::COLOR_BGR2GRAY);
            } else if (small.channels() == 4) {
                cv::cvtColor(small, gray, cv::COLOR_BGRA2GRAY);
            } else {
                gray = small;
            }
            return calculateMedianHash(gray);
        }
        case HashAlgorithm::VerticalDifference:
            return calculateVerticalDifferenceHash(img);
        case HashAlgorithm::Neighborhood:
            return calculateNeighborhoodHash(img);
        case HashAlgorithm::Projection:
            return calculateProjectionHash(img);
        case HashAlgorithm::Perceptual:
            return calculatePerceptualHash(img);
        case HashAlgorithm::Count:
            break;
    }
    return std::nullopt;
}

}  // namespace

const char *algorithmName(HashAlgorithm algorithm) {
    switch (algorithm) {
        case HashAlgorithm::Average:            return "aHash (average)";
        case HashAlgorithm::Difference:         return "dHash (difference)";
        case HashAlgorithm::Median:             return "mHash (median)";
        case HashAlgorithm::VerticalDifference: return "vHash (vertical difference)";
        case HashAlgorithm::Neighborhood:       return "nHash (neighborhood)";
        case HashAlgorithm::Projection:         return "prHash (projection)";
        case HashAlgorithm::Perceptual:         return "pHash (DCT)";
        case HashAlgorithm::Count:              break;
    }
    return "?";
}

void ChangeDetector::setAlgorithm(HashAlgorithm algorithm) {
    algorithm_ = algorithm;
    reset();
}

void ChangeDetector::setGrid(int cols, int rows) {
    cols_ = std::max(1, cols);
    rows_ = std::max(1, rows);
    reset();
}

void ChangeDetector::setMode(CompareMode mode) {
    mode_ = mode;
    reset();
}

void ChangeDetector::reset() {
    baseline_.clear();
}

ChangeResult ChangeDetector::process(const cv::Mat &frame) {
    ChangeResult result;
    if (frame.empty()) {
        return result;
    }

    // a cell must be at least 1 pixel wide and high
    const int cols = std::min(cols_, frame.cols);
    const int rows = std::min(rows_, frame.rows);

    std::vector<std::optional<uint64_t>> current;
    current.reserve(static_cast<size_t>(cols) * rows + 1);

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            const int x0 = c * frame.cols / cols;
            const int x1 = (c + 1) * frame.cols / cols;
            const int y0 = r * frame.rows / rows;
            const int y1 = (r + 1) * frame.rows / rows;
            const cv::Rect cell(x0, y0, x1 - x0, y1 - y0);

            result.cells.push_back(cell);
            current.push_back(hashImage(algorithm_, frame(cell)));
        }
    }
    current.push_back(hashImage(algorithm_, frame));

    result.distances.assign(result.cells.size(), 0);

    if (baseline_.size() == current.size()) {
        for (size_t i = 0; i < result.cells.size(); i++) {
            if (current[i] && baseline_[i]) {
                result.distances[i] = hammingDistance(*current[i], *baseline_[i]);
            }
        }
        if (current.back() && baseline_.back()) {
            result.globalDistance = hammingDistance(*current.back(), *baseline_.back());
        }
    }

    if (mode_ == CompareMode::PreviousFrame || baseline_.size() != current.size()) {
        baseline_ = std::move(current);
    }

    return result;
}