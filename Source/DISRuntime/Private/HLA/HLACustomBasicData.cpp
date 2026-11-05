// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLACustomBasicData.h"

//Unreal Engine headers
#include "Misc/AssertionMacros.h"

//Standard library headers
#include <array>
#include <utility>

namespace
{
	using FCustomBasicFactoryFn = std::unique_ptr<rti1516_2025::DataElement>(*)(uint64_t);
	
	/// <summary>
	/// Maps a table index to template arguments for THLACustomBasicData. The index packs the three parameters as: (ByteCount - 1) * 4 + (BigEndian ? 2 : 0) + (IsSigned ? 1 : 0)
	/// </summary>
	/// <typeparam name="Index">The packed table index to decode into ByteCount, BigEndian and IsSigned.</typeparam>
	template<size_t Index>
	struct FCustomBasicDispatch
	{
		static constexpr size_t ByteCount = Index / 4 + 1;
		static constexpr bool   BigEndian = (Index / 2) % 2 != 0;
		static constexpr bool   IsSigned = Index % 2 != 0;

		static std::unique_ptr<rti1516_2025::DataElement> Make(uint64_t Value)
		{
			return std::make_unique<THLACustomBasicData<ByteCount, BigEndian, IsSigned>>(Value);
		}
	};

	/// <summary>
	/// Builds a table of factory functions, one per Index in the sequence.
	/// </summary>
	/// <typeparam name="Is">The pack of table indices, each used to instantiate FCustomBasicDispatch.</typeparam>
	/// <returns>An array where entry N is the factory function from FCustomBasicDispatch<N>.</returns>
	template<size_t... Is>
	constexpr std::array<FCustomBasicFactoryFn, sizeof...(Is)> BuildDispatchTable(std::index_sequence<Is...>)
	{
		return { &FCustomBasicDispatch<Is>::Make... };
	}
}

std::unique_ptr<rti1516_2025::DataElement> MakeCustomBasicDataRuntime(size_t ByteCount, bool BigEndian, bool IsSigned, uint64_t Value)
{
	static const auto Table = BuildDispatchTable(std::make_index_sequence<32>{});
	check(ByteCount >= 1 && ByteCount <= 8);
	return Table[(ByteCount - 1) * 4 + (BigEndian ? 2 : 0) + (IsSigned ? 1 : 0)](Value);
}