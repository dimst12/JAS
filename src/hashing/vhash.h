//
// Created by dmytros on 11/3/26.
//

#pragma once

#include <cstdint>
#include <optional>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

std::optional<uint64_t> calculateVerticalDifferenceHash(const cv::Mat &inputImg);