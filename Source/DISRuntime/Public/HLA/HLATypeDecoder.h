// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLATypeRegistryDefs.h"

#include <stdexcept>
#include <string>

//Forward declarations
class HLATypeRegistry;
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
			throw std::runtime_error("Error reading bytes in HLATypeDecoder. The bytes being read resulted in an out-of-bounds read. Tried to read " + std::to_string(Bytes) +
				" bytes, but only had " + std::to_string(Size - Offset) + " bytes remaining.");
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
class DISRUNTIME_API HLATypeDecoder
{
public:
	HLATypeDecoder(HLATypeRegistry& TypeRegistry) : Registry(TypeRegistry) {};
	~HLATypeDecoder();

	/**
	 * Decodes the given VariableLengthData into an HLADecodedValue.
	 * @param AttributeToDecode The associated attribute information for the DataToDecode. Used to lookup decoding info from the FOM XML registry.
	 * @param DataToDecode The HLA VariableLengthData to decode.
	 * @return The decoded DataToDecode in a generic HLADecodedValue type.
	 * @throws std::runtime_error If the AttributeToDecode was not contained in the FOM XML, if the DataToDecode was of unknown type, or if an unexpected error occurred
	 */
	UHLAValue* DecodeAttribute(const HLAObjectAttribute& AttributeToDecode, const rti1516_2025::VariableLengthData& DataToDecode);
	/**
	 * Decodes the given VariableLengthData into an HLADecodedValue.
	 * @param ParameterToDecode The associated parameter information for the DataToDecode. Used to lookup decoding info from the FOM XML registry.
	 * @param DataToDecode The HLA VariableLengthData to decode.
	 * @return The decoded DataToDecode in a generic HLADecodedValue type.
	 * @throws std::runtime_error If the ParameterToDecode was not contained in the FOM XML, if the DataToDecode was of unknown type, or if an unexpected error occurred
	 */
	UHLAValue* DecodeParameter(const HLAInteractionParameter& ParameterToDecode, const rti1516_2025::VariableLengthData& DataToDecode);

private:
	UHLAValue* FindAndDecodeDataType(const FString& DataTypeToFind, ByteReader& Reader);
	UHLAValue* DecodeDataType(const HLABaseType& DataTypeToDecode, ByteReader& Reader);
	UHLAValue* DecodeBasicDataType(const HLABasicType& BasicTypeToDecode, ByteReader& Reader);
	UHLAValue* DecodeSimpleDataType(const HLASimpleType& SimpleTypeToDecode, ByteReader& Reader);
	UHLAValue* DecodeEnumDataType(const HLAEnumType& EnumTypeToDecode, ByteReader& Reader);
	UHLAValue* DecodeArrayDataType(const HLAArrayType& ArrayTypeToDecode, ByteReader& Reader);
	UHLAValue* DecodeFixedDataType(const HLAFixedType& FixedTypeToDecode, ByteReader& Reader);
	UHLAValue* DecodeVariantDataType(const HLAVariantType& VariantTypeToDecode, ByteReader& Reader);

	HLATypeRegistry& Registry;
};
