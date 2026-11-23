//
// Created by dmytros on 10/18/26.
//
#pragma once

#include <cstdint>
#include <optional>
#include <string>

std::string toHexString(uint64_t hash);

std::optional<uint64_t> parseHexString(const std::string& str);
