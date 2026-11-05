// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"

//Standard library headers
#include <variant>

using HLADataElementValue = std::variant<uint64_t, int64_t, double, bool, FString, TArray<uint8>>;

/// <summary>
/// Attempts to get the value of the given HLADataElementValue as a uint64.
/// </summary>
/// <param name="DataElementValue">The value to get as a uint64.</param>
/// <returns>The uint64 value.</returns>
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

/// <summary>
/// Attempts to get the value of the given HLADataElementValue as a int64.
/// </summary>
/// <param name="DataElementValue">The value to get as a int64.</param>
/// <returns>The int64 value.</returns>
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

/// <summary>
/// Attempts to get the value of the given HLADataElementValue as a double.
/// </summary>
/// <param name="DataElementValue">The value to get as a double.</param>
/// <returns>The double value.</returns>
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

/// <summary>
/// Attempts to get the value of the given HLADataElementValue as a bool.
/// </summary>
/// <param name="DataElementValue">The value to get as a bool.</param>
/// <returns>The bool value.</returns>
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

/// <summary>
/// Attempts to get the value of the given HLADataElementValue as a FString.
/// </summary>
/// <param name="DataElementValue">The value to get as a FString.</param>
/// <returns>The FString value.</returns>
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

/// <summary>
/// Attempts to get the value of the given HLADataElementValue as a TArray<uint8>.
/// </summary>
/// <param name="DataElementValue">The value to get as a TArray<uint8>.</param>
/// <returns>The TArray<uint8> value.</returns>
inline TArray<uint8> CoerceBytes(const HLADataElementValue& DataElementValue)
{
	return std::visit([](auto&& Val) -> TArray<uint8>
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, TArray<uint8>>) { return Val; }
			else { return TArray<uint8>(); }
		}, DataElementValue);
}