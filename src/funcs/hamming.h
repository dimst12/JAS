//
// Created by dmytros on 10/17/26.
//

#pragma once

#include <optional>
#include <string>

int calculateHammingDistance(uint64_t hash1, uint64_t hash2);
int calculateHammingDistance(const std::string &hashStr1, const std::string &hashStr2);
int calculateHammingDistance(const std::optional<uint64_t>& hash1, const std::optional<uint64_t>& hash2);