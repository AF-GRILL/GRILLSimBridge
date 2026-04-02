// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLATypeDecoderValues.h"

#include <string>

//Forward declarations
class UHLATypeRegistry;
struct HLAObjectAttribute;
struct HLABaseType;
struct HLABasicType;
struct HLASimpleType;
struct HLAEnumType;
struct HLAArrayType;
struct HLAFixedType;
struct HLAVariantType;

namespace rti1516_2025
{
	class VariableLengthData;
}

struct ByteReader
{
	const uint8_t* Data;
	size_t Size;
	size_t Offset;

	ByteReader(const uint8_t* Data, size_t Size, size_t Offset = 0) : Data(Data), Size(Size), Offset(Offset) {}

	void Require(size_t Bytes) const
	{
		
		if (Bytes > Size - Offset)
		{
			//TODO: Verify this properly catches issues -- Should probably handle similar to decoding PDUs and having overflow (i.e. skipping this decode and printing out error message)
		}
	}

	uint8_t ReadUInt8()
	{
		Require(sizeof(uint8_t));

		return Data[Offset++];
	}

	template<typename T>
	T ReadUInt(bool IsBigEndian)
	{
		Require(sizeof(T));

		T hlaUInt;
		memcpy(&hlaUInt, Data + Offset, sizeof(T));
		Offset += sizeof(T);

		if (IsBigEndian)
		{
			hlaUInt = ByteSwap(hlaUInt);
		}

		return hlaUInt;
	}

	uint16_t ReadUInt16(bool IsBigEndian)
	{
		return ReadUInt<uint16_t>(IsBigEndian);
	}

	uint32_t ReadUInt32(bool IsBigEndian)
	{
		return ReadUInt<uint32_t>(IsBigEndian);
	}

	uint64_t ReadUInt64(bool IsBigEndian)
	{
		return ReadUInt<uint64_t>(IsBigEndian);
	}
};

/**
 * 
 */
class DISRUNTIME_API UHLATypeDecoder
{
public:
	UHLATypeDecoder(UHLATypeRegistry& TypeRegistry) : Registry(TypeRegistry) {};
	~UHLATypeDecoder();

	HLADecodedValue DecodeAttribute(const HLAObjectAttribute& AttributeToDecode, const rti1516_2025::VariableLengthData& DataToDecode);

private:
	HLABaseType* FindDataType(const std::string& DataTypeToFind);
	HLADecodedValue FindAndDecodeDataType(const std::string& DataTypeToFind, ByteReader& Reader);
	HLADecodedValue DecodeDataType(HLABaseType& DataTypeToDecode, ByteReader& Reader);
	HLADecodedValue DecodeBasicDataType(const HLABasicType& BasicTypeToDecode, ByteReader& Reader);
	HLADecodedValue DecodeSimpleDataType(const HLASimpleType& SimpleTypeToDecode, ByteReader& Reader);
	HLADecodedValue DecodeEnumDataType(const HLAEnumType& EnumTypeToDecode, ByteReader& Reader);
	HLADecodedValue DecodeArrayDataType(const HLAArrayType& ArrayTypeToDecode, ByteReader& Reader);
	HLADecodedValue DecodeFixedDataType(const HLAFixedType& FixedTypeToDecode, ByteReader& Reader);
	HLADecodedValue DecodeVariantDataType(const HLAVariantType& VariantTypeToDecode, ByteReader& Reader);

	UHLATypeRegistry& Registry;
};
