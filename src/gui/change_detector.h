//
// Created by dmytros on 11/4/26.
//

#pragma once

#include <optional>
#include <vector>

#include <opencv2/core.hpp>

/**
 * @brief Perceptual hash algorithms available to the change detector.
 *
 * `Count` is not an algorithm, it only gives the number of entries.
 */
enum class HashAlgorithm {
    Average,
    Difference,
    Median,
    VerticalDifference,
    Neighborhood,
    Projection,
    Perceptual,
    Wavelet,
    Count
};

/**
 * @brief What the current frame is compared with.
 */
enum class CompareMode {
    PreviousFrame,   ///< finds motion: every frame is compared with the one before it
    ReferenceFrame   ///< finds deviation: every frame is compared with a fixed frame
};

/**
 * @brief Result of processing one frame.
 *
 * `cells[i]` is the rectangle of the i-th grid cell (row-major order) and
 * `distances[i]` is the Hamming distance (0..64) between the hash of that cell
 * and the hash of the same cell in the baseline frame. The threshold is not
 * applied here, so the caller can change it without reprocessing the frame.
 */
struct ChangeResult {
    std::vector<cv::Rect> cells;
    std::vector<int> distances;
    int globalDistance = 0;  ///< Hamming distance of the whole-frame hashes
};

/**
 * @brief Human readable name of a hash algorithm (for the UI).
 * @param algorithm Algorithm to describe.
 * @return Static C string, e.g. "dHash".
 */
const char *algorithmName(HashAlgorithm algorithm);

/**
 * @brief Localizes changes between video frames with perceptual hashes.
 *
 * The frame is split into a cols x rows grid. Each cell is hashed on its own
 * and compared (Hamming distance) with the same cell of the baseline frame.
 * Cells with a large distance are the places where the picture changed.
 * The class does not depend on Qt, so it can be reused in the console app.
 */
class ChangeDetector {
public:
    /**
     * @brief Sets the hash algorithm and forgets the baseline.
     * @param algorithm Algorithm used for every cell.
     */
    void setAlgorithm(HashAlgorithm algorithm);

    /**
     * @brief Sets the grid size and forgets the baseline.
     * @param cols Number of columns (>= 1).
     * @param rows Number of rows (>= 1).
     */
    void setGrid(int cols, int rows);

    /**
     * @brief Sets what frames are compared with and forgets the baseline.
     * @param mode Previous frame or fixed reference frame.
     */
    void setMode(CompareMode mode);

    /**
     * @brief Forgets the baseline; the next processed frame becomes the new one.
     */
    void reset();

    /**
     * @brief Hashes all grid cells of a frame and compares them with the baseline.
     *
     * The first frame after reset() has nothing to compare with, so all
     * distances are 0. In PreviousFrame mode the baseline is replaced by the
     * current frame after every call; in ReferenceFrame mode it stays fixed.
     *
     * @param frame BGR or grayscale video frame.
     * @return Cells, their distances and the whole-frame distance.
     */
    ChangeResult process(const cv::Mat &frame);

private:
    HashAlgorithm algorithm_ = HashAlgorithm::Difference;
    CompareMode mode_ = CompareMode::PreviousFrame;
    int cols_ = 16;
    int rows_ = 9;
    // cell hashes in row-major order, the last element is the whole-frame hash
    std::vector<std::optional<uint64_t>> baseline_;
};
