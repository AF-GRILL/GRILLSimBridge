// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include <variant>

using HLADataElementValue = std::variant<uint64_t, int64_t, double, bool, FString, TArray<uint8>>;

inline uint64_t CoerceUInt(const HLADataElementValue& V)
{
	return std::visit([](auto&& Val) -> uint64_t
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return FCString::Strtoui64(*Val, nullptr, 10); }
			else if constexpr (std::is_same_v<T, bool>) { return Val ? 1 : 0; }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return 0; }
			else { return static_cast<uint64_t>(Val); }
		}, V);
}

inline int64_t CoerceInt(const HLADataElementValue& V)
{
	return std::visit([](auto&& Val) -> int64_t
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return FCString::Strtoi64(*Val, nullptr, 10); }
			else if constexpr (std::is_same_v<T, bool>) { return Val ? 1 : 0; }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return 0; }
			else { return static_cast<int64_t>(Val); }
		}, V);
}

inline double CoerceDouble(const HLADataElementValue& V)
{
	return std::visit([](auto&& Val) -> double
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return FCString::Atod(*Val); }
			else if constexpr (std::is_same_v<T, bool>) { return Val ? 1 : 0; }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return 0; }
			else { return static_cast<double>(Val); }
		}, V);
}

inline bool CoerceBool(const HLADataElementValue& V)
{
	return std::visit([](auto&& Val) -> bool
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, FString>) { return static_cast<FString>(Val).Equals("true", ESearchCase::IgnoreCase); }
			else if constexpr (std::is_same_v<T, bool>) { return Val; }
			else if constexpr (std::is_same_v<T, TArray<uint8>>) { return 0; }
			else { return Val != 0; }
		}, V);
}

inline FString CoerceString(const HLADataElementValue& V)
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
		}, V);
}

inline TArray<uint8> CoerceBytes(const HLADataElementValue& V)
{
	return std::visit([](auto&& Val) -> TArray<uint8>
		{
			using T = std::decay_t<decltype(Val)>;
			if constexpr (std::is_same_v<T, TArray<uint8>>) { return Val; }
			else { return TArray<uint8>(); }
		}, V);
}