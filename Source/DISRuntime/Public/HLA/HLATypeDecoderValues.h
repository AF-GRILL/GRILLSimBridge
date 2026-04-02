// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <variant>
#include <vector>
#include <unordered_map>
#include <string>

// Forward declare
struct HLADecodedValue;

// Primitive values
using HLADecodedPrimitive = std::variant<
    int8_t, uint8_t,
    int16_t, uint16_t,
    int32_t, uint32_t,
    int64_t, uint64_t,
    float, double
>;

// Recursive containers
using HLADecodedArray = std::vector<HLADecodedValue>;
using HLADecodedStruct = std::unordered_map<std::string, HLADecodedValue>;

// Main value type
struct HLADecodedValue
{
    std::variant<
        HLADecodedPrimitive,
        HLADecodedArray,
        HLADecodedStruct
    > Value;

    
};

template<typename T>
const T* GetPrimitive(const HLADecodedValue& Value)
{
    if (auto primitive = std::get_if<HLADecodedPrimitive>(&Value.Value))
    {
        return std::get_if<T>(primitive);
    }
    return nullptr;
}