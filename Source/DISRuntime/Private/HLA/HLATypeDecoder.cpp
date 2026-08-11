// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLATypeDecoder.h"
#include "HLA/HLATypeRegistry.h"

#include <RTI/encoding/BasicDataElements.h>
#include <RTI/VariableLengthData.h>

using namespace rti1516_2025;

HLATypeDecoder::~HLATypeDecoder()
{
}

UHLAValue* HLATypeDecoder::DecodeAttribute(const HLAObjectAttribute& AttributeToDecode, const rti1516_2025::VariableLengthData& DataToDecode)
{
	const uint8_t* bytes = static_cast<const uint8_t*>(DataToDecode.data());

	ByteReader reader = ByteReader(bytes, DataToDecode.size());

	return FindAndDecodeDataType(AttributeToDecode.DataType, reader);
}

UHLAValue* HLATypeDecoder::DecodeParameter(const HLAInteractionParameter& ParameterToDecode, const rti1516_2025::VariableLengthData& DataToDecode)
{
	const uint8_t* bytes = static_cast<const uint8_t*>(DataToDecode.data());

	ByteReader reader = ByteReader(bytes, DataToDecode.size());

	return FindAndDecodeDataType(ParameterToDecode.DataType, reader);
}

UHLAValue* HLATypeDecoder::DecodeDataType(const HLABaseType& DataTypeToDecode, ByteReader& Reader)
{
	switch (DataTypeToDecode.GetKind())
	{
	case HLATypeKind::BASIC:
		return DecodeBasicDataType(static_cast<const HLABasicType&>(DataTypeToDecode), Reader);
	case HLATypeKind::SIMPLE:
		return DecodeSimpleDataType(static_cast<const HLASimpleType&>(DataTypeToDecode), Reader);
	case HLATypeKind::ENUM:
		return DecodeEnumDataType(static_cast<const HLAEnumType&>(DataTypeToDecode), Reader);
	case HLATypeKind::ARRAY:
		return DecodeArrayDataType(static_cast<const HLAArrayType&>(DataTypeToDecode), Reader);
	case HLATypeKind::FIXED_RECORD:
		return DecodeFixedDataType(static_cast<const HLAFixedType&>(DataTypeToDecode), Reader);
	case HLATypeKind::VARIANT_RECORD:
		return DecodeVariantDataType(static_cast<const HLAVariantType&>(DataTypeToDecode), Reader);
	default:
		throw std::runtime_error("Unknown HLATypeKind: " +
			std::to_string(static_cast<int>(DataTypeToDecode.GetKind())));
	}
}

UHLAValue* HLATypeDecoder::FindAndDecodeDataType(const FString& DataTypeToFind, ByteReader& Reader)
{
	const HLABaseType& attribute = Registry.FindDataType(DataTypeToFind);
	return DecodeDataType(attribute, Reader);
}

UHLAValue* HLATypeDecoder::DecodeBasicDataType(const HLABasicType& BasicTypeToDecode, ByteReader& Reader)
{
	UHLAValue* hlaValue = NewObject<UHLAValue>();

	switch (BasicTypeToDecode.PrimitiveType)
	{
	case HLAPrimitiveType::FLOAT:
	{
		uint32_t temp = Reader.ReadUInt32(BasicTypeToDecode.BigEndian);

		float hlaFloat;
		std::memcpy(&hlaFloat, &temp, sizeof(hlaFloat));
		hlaValue->NumericValue = hlaFloat;
		return hlaValue;
	}
	case HLAPrimitiveType::DOUBLE:
	{
		uint64_t temp = Reader.ReadUInt64(BasicTypeToDecode.BigEndian);

		double hlaDouble;
		std::memcpy(&hlaDouble, &temp, sizeof(hlaDouble));
		hlaValue->NumericValue = hlaDouble;
		return hlaValue;
	}
	case HLAPrimitiveType::INT8:
	{
		hlaValue->NumericValue = static_cast<int8_t>(Reader.ReadUInt8());
		return hlaValue;
	}
	case HLAPrimitiveType::INT16:
	{
		hlaValue->NumericValue = static_cast<int16_t>(Reader.ReadUInt16(BasicTypeToDecode.BigEndian));
		return hlaValue;
	}
	case HLAPrimitiveType::INT32:
	{
		hlaValue->NumericValue = static_cast<int32_t>(Reader.ReadUInt32(BasicTypeToDecode.BigEndian));
		return hlaValue;
	}
	case HLAPrimitiveType::INT64:
	{
		hlaValue->NumericValue = static_cast<int64_t>(Reader.ReadUInt64(BasicTypeToDecode.BigEndian));
		return hlaValue;
	}
	case HLAPrimitiveType::UINT8:
	{
		hlaValue->NumericValue = Reader.ReadUInt8();
		return hlaValue;
	}
	case HLAPrimitiveType::UINT16:
	{
		hlaValue->NumericValue = Reader.ReadUInt16(BasicTypeToDecode.BigEndian);
		return hlaValue;
	}
	case HLAPrimitiveType::UINT32:
	{
		hlaValue->NumericValue = Reader.ReadUInt32(BasicTypeToDecode.BigEndian);
		return hlaValue;
	}
	case HLAPrimitiveType::UINT64:
	{
		hlaValue->NumericValue = Reader.ReadUInt64(BasicTypeToDecode.BigEndian);
		return hlaValue;
	}
	default:
		throw std::runtime_error("Unknown HLAPrimitiveType: " +
			std::to_string(static_cast<int>(BasicTypeToDecode.PrimitiveType)));
	}
}

UHLAValue* HLATypeDecoder::DecodeSimpleDataType(const HLASimpleType& SimpleTypeToDecode, ByteReader& Reader)
{
	return DecodeBasicDataType(SimpleTypeToDecode.Representation, Reader);
}

UHLAValue* HLATypeDecoder::DecodeEnumDataType(const HLAEnumType& EnumTypeToDecode, ByteReader& Reader)
{
	return DecodeBasicDataType(EnumTypeToDecode.Representation, Reader);
}

UHLAValue* HLATypeDecoder::DecodeArrayDataType(const HLAArrayType& ArrayTypeToDecode, ByteReader& Reader)
{
	UHLAValue* decodedArray = NewObject<UHLAValue>();
	//TODO: Verify that Variable Arrays pass the number of array entries as part of the bytes...
	uint32_t arrayEntries = (ArrayTypeToDecode.IsVariableArray) ? Reader.ReadUInt32(true) : ArrayTypeToDecode.FixedArrayCardinality;

	if (arrayEntries < 0 || arrayEntries > 2147483647)
	{
		throw std::runtime_error("Received array data type that is of different size than expected. Expected size between 0 and 2,147,483,647 but received: " +
			std::to_string(arrayEntries));
	}

	//All entries in the array are of the same type. Only do lookup once
	const HLABaseType& arrayType = Registry.FindDataType(ArrayTypeToDecode.DataType);

	for (uint32_t i = 0; i < arrayEntries; ++i)
	{
		decodedArray->ArrayElements.Add(DecodeDataType(arrayType, Reader));
	}

	return decodedArray;
}

UHLAValue* HLATypeDecoder::DecodeFixedDataType(const HLAFixedType& FixedTypeToDecode, ByteReader& Reader)
{
	UHLAValue* decodedStruct = NewObject<UHLAValue>();
	TMap<FString, HLABaseType> cachedFields;

	for (const HLAFixedField& field : FixedTypeToDecode.Fields)
	{
		FString fieldDataType = field.DataType;

		if (const auto& cachedField = cachedFields.Find(fieldDataType); cachedField)
		{
			decodedStruct->StructFields.Add(cachedField->Name, DecodeDataType(*cachedField, Reader));
		}
		else
		{
			const HLABaseType& fieldType = Registry.FindDataType(field.DataType);
			cachedFields.Add(fieldDataType, fieldType);
			decodedStruct->StructFields.Add(fieldType.Name, DecodeDataType(fieldType, Reader));
		}
	}

	return decodedStruct;
}

UHLAValue* HLATypeDecoder::DecodeVariantDataType(const HLAVariantType& VariantTypeToDecode, ByteReader& Reader)
{
	UHLAValue* decodedResult = NewObject<UHLAValue>();

	//Get the enum data for the Variant's discriminant
	if (const auto& enumTypeRegistryEntry = Registry.EnumTypes.Find(VariantTypeToDecode.DiscriminantDataType); enumTypeRegistryEntry)
	{
		//Decode the discriminator bytes
		decodedResult = DecodeBasicDataType(enumTypeRegistryEntry->Representation, Reader);

		if (const auto& enumName = enumTypeRegistryEntry->EnumEntries.Find(decodedResult->AsInt64()); enumName)
		{
			if (const auto& alternative = VariantTypeToDecode.EnumToAlternatives.Find(*enumName); alternative)
			{
				decodedResult->StructFields.Add(alternative->Name, FindAndDecodeDataType(alternative->DataType, Reader));
			}
			else
			{
				throw std::runtime_error("Variant data alternative was not contained in any of the given FOM XMLs. Unknown alternative: " + std::string(TCHAR_TO_UTF8(enumName))
					+ " for variant data: " + std::string(TCHAR_TO_UTF8(*VariantTypeToDecode.Name)));
			}
		}
		else
		{
			throw std::runtime_error("Variant data enum type was not contained in any of the given FOM XMLs. Unknown enum value: " +
				std::to_string(decodedResult->AsInt64()) + " for enum: " + std::string(TCHAR_TO_UTF8(*VariantTypeToDecode.DiscriminantDataType)) + "for variant data : "
				+ std::string(TCHAR_TO_UTF8(*VariantTypeToDecode.Name)));
		}
	}
	else
	{
		throw std::runtime_error("Enum type was not contained in any of the given FOM XMLs. Unknown enum type: " + std::string(TCHAR_TO_UTF8(*VariantTypeToDecode.DiscriminantDataType)));
	}

	return decodedResult;
}