//
// Created by dmytros on 10/18/26.
//

#pragma once

#include <optional>

#include <opencv2/opencv.hpp>

std::optional<uint64_t> calculateDifferenceHash(const cv::Mat& inputImg);
