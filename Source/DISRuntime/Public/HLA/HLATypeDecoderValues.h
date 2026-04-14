// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <variant>
#include <vector>
#include <unordered_map>
#include <string>

namespace TypeDecoder
{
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
        std::variant<HLADecodedPrimitive, HLADecodedArray, HLADecodedStruct> Value;
    };

    template<typename T>
    inline const T* GetDecodedPrimitiveType(const HLADecodedValue& Value)
    {
        return std::get_if<T>(&Value.Value);
    }

    inline const HLADecodedPrimitive* GetDecodedPrimitive(const HLADecodedValue& Value)
    {
        return std::get_if<HLADecodedPrimitive>(&Value.Value);
    }

    inline const HLADecodedArray* GetDecodedArray(const HLADecodedValue& Value)
    {
        return std::get_if<HLADecodedArray>(&Value.Value);
    }

    inline const HLADecodedStruct* GetDecodedStruct(const HLADecodedValue& Value)
    {
        return std::get_if<HLADecodedStruct>(&Value.Value);
    }

    std::string DecodedValueToString(const HLADecodedPrimitive& value);
    std::string DecodedValueToString(const HLADecodedArray& arr);
    std::string DecodedValueToString(const HLADecodedStruct& obj);
    std::string DecodedValueToString(const HLADecodedValue& value);

    inline std::string DecodedValueToString(const HLADecodedPrimitive& Value)
    {
        return std::visit([](auto&& v) -> std::string
            {
                return std::to_string(v);
            }, Value);
    }

    inline std::string DecodedValueToString(const HLADecodedArray& Value)
    {
        std::string result = "[";
        bool first = true;
        for (const auto& elem : Value)
        {
            if (!first) result += ", ";
            result += DecodedValueToString(elem);
            first = false;
        }
        result += "]";
        return result;
    }

    inline std::string DecodedValueToString(const HLADecodedStruct& Value)
    {
        std::string result = "{";
        bool first = true;
        for (const auto& [key, val] : Value)
        {
            if (!first) result += ", ";
            result += "\"" + key + "\": " + DecodedValueToString(val);
            first = false;
        }
        result += "}";
        return result;
    }

    inline std::string DecodedValueToString(const HLADecodedValue& Value)
    {
        return std::visit([](auto&& v) -> std::string
            {
                return DecodedValueToString(v);
            }, Value.Value);
    }
}