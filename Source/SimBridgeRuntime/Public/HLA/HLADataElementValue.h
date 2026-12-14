// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"

//Standard library headers
#include <variant>

using HLADataElementValue = std::variant<uint64_t, int64_t, double, bool, FString, TArray<uint8>>;

/**
 * Attempts to get the value of the given HLADataElementValue as a uint64.
 * @param DataElementValue The value to get as a uint64.
 * @return The uint64 value.
 */
inline uint64_t CoerceUInt(const HLADataElementValue& DataElementValue)
{
	return std::visit([](auto&& Val) -> uint64_t
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return FCString::Strtoui64(*Val, nullptr, 10); }
			else if constexpr (std::is_same_v<T, bool>) { return Val ? 1 : 0; }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return 0; }
			else { return static_cast<uint64_t>(Val); }
		}, DataElementValue);
}

/**
 * Attempts to get the value of the given HLADataElementValue as a int64.
 * @param DataElementValue The value to get as a int64.
 * @return The int64 value.
 */
inline int64_t CoerceInt(const HLADataElementValue& DataElementValue)
{
	return std::visit([](auto&& Val) -> int64_t
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return FCString::Strtoi64(*Val, nullptr, 10); }
			else if constexpr (std::is_same_v<T, bool>) { return Val ? 1 : 0; }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return 0; }
			else { return static_cast<int64_t>(Val); }
		}, DataElementValue);
}

/**
 * Attempts to get the value of the given HLADataElementValue as a double.
 * @param DataElementValue The value to get as a double.
 * @return The double value.
 */
inline double CoerceDouble(const HLADataElementValue& DataElementValue)
{
	return std::visit([](auto&& Val) -> double
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return FCString::Atod(*Val); }
			else if constexpr (std::is_same_v<T, bool>) { return Val ? 1 : 0; }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return 0; }
			else { return static_cast<double>(Val); }
		}, DataElementValue);
}

/**
 * Attempts to get the value of the given HLADataElementValue as a bool.
 * @param DataElementValue The value to get as a bool.
 * @return The bool value.
 */
inline bool CoerceBool(const HLADataElementValue& DataElementValue)
{
	return std::visit([](auto&& Val) -> bool
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return static_cast<FString>(Val).Equals("true", ESearchCase::IgnoreCase); }
			else if constexpr (std::is_same_v<T, bool>) { return Val; }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return 0; }
			else { return Val != 0; }
		}, DataElementValue);
}

/**
 * Attempts to get the value of the given HLADataElementValue as a FString.
 * @param DataElementValue The value to get as a FString.
 * @return The FString value.
 */
inline FString CoerceString(const HLADataElementValue& DataElementValue)
{
	return std::visit([](auto&& Val) -> FString
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return static_cast<FString>(Val); }
			else if constexpr (std::is_same_v<T, bool>) { return Val ? "true" : "false"; }
			else if constexpr (std::is_same_v<T, int64_t>) { return FString::Printf(TEXT("%lld"), Val); }
			else if constexpr (std::is_same_v<T, uint64_t>) { return FString::Printf(TEXT("%llu"), Val); }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return FString::Printf(TEXT("<%d bytes>"), Val.Num()); }
			else { return FString::Printf(TEXT("%.17g"), Val); }
		}, DataElementValue);
}

/**
 * Attempts to get the value of the given HLADataElementValue as a TArray<uint8>.
 * @param DataElementValue The value to get as a TArray<uint8>.
 * @return The TArray<uint8> value.
 */
inline TArray<uint8> CoerceBytes(const HLADataElementValue& DataElementValue)
{
	return std::visit([](auto&& Val) -> TArray<uint8>
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, TArray<uint8>>) { return Val; }
			else { return TArray<uint8>(); }
		}, DataElementValue);
}