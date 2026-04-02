// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HlaTypeDecoder.h"
#include "HLA/HLATypeRegistry.h"
#include "HLA/HLATypeRegistryDefs.h"

#include <RTI/encoding/BasicDataElements.h>
#include <RTI/VariableLengthData.h>

using namespace rti1516_2025;

UHLATypeDecoder::~UHLATypeDecoder()
{
}

HLADecodedValue UHLATypeDecoder::DecodeAttribute(const HLAObjectAttribute& AttributeToDecode, const rti1516_2025::VariableLengthData& DataToDecode)
{
	const uint8_t* bytes = static_cast<const uint8_t*>(DataToDecode.data());

	ByteReader reader = ByteReader(bytes, DataToDecode.size());

	return FindAndDecodeDataType(AttributeToDecode.DataType, reader);
}

HLADecodedValue UHLATypeDecoder::DecodeDataType(HLABaseType& DataTypeToDecode, ByteReader& Reader)
{
	switch (DataTypeToDecode.GetKind())
	{
	case HLATypeKind::BASIC:
		return DecodeBasicDataType(*static_cast<HLABasicType*>(&DataTypeToDecode), Reader);
	case HLATypeKind::SIMPLE:
		return DecodeSimpleDataType(*static_cast<HLASimpleType*>(&DataTypeToDecode), Reader);
	case HLATypeKind::ENUM:
		return DecodeEnumDataType(*static_cast<HLAEnumType*>(&DataTypeToDecode), Reader);
	case HLATypeKind::ARRAY:
		return DecodeArrayDataType(*static_cast<HLAArrayType*>(&DataTypeToDecode), Reader);
	case HLATypeKind::FIXED_RECORD:
		return DecodeFixedDataType(*static_cast<HLAFixedType*>(&DataTypeToDecode), Reader);
	case HLATypeKind::VARIANT_RECORD:
		return DecodeVariantDataType(*static_cast<HLAVariantType*>(&DataTypeToDecode), Reader);
	default:
		//TODO: Figure out what to do with unknown...
		break;
	}
}

HLABaseType* UHLATypeDecoder::FindDataType(const std::string& DataTypeToFind)
{
	if (const auto& basicTypeRegistryEntry = Registry.BasicTypes.find(DataTypeToFind); basicTypeRegistryEntry != Registry.BasicTypes.end())
	{
		return &basicTypeRegistryEntry->second;
	}
	else if (const auto& simpleTypeRegistryEntry = Registry.SimpleTypes.find(DataTypeToFind); simpleTypeRegistryEntry != Registry.SimpleTypes.end())
	{
		return &simpleTypeRegistryEntry->second;
	}
	else if (const auto& enumTypeRegistryEntry = Registry.EnumTypes.find(DataTypeToFind); enumTypeRegistryEntry != Registry.EnumTypes.end())
	{
		return &enumTypeRegistryEntry->second;
	}
	else if (const auto& arrayTypeRegistryEntry = Registry.ArrayTypes.find(DataTypeToFind); arrayTypeRegistryEntry != Registry.ArrayTypes.end())
	{
		return &arrayTypeRegistryEntry->second;
	}
	else if (const auto& fixedTypeRegistryEntry = Registry.FixedTypes.find(DataTypeToFind); fixedTypeRegistryEntry != Registry.FixedTypes.end())
	{
		return &fixedTypeRegistryEntry->second;
	}
	else if (const auto& variantTypeRegistryEntry = Registry.VariantTypes.find(DataTypeToFind); variantTypeRegistryEntry != Registry.VariantTypes.end())
	{
		return &variantTypeRegistryEntry->second;
	}
	else
	{
		return nullptr;
	}
}

HLADecodedValue UHLATypeDecoder::FindAndDecodeDataType(const std::string& DataTypeToFind, ByteReader& Reader)
{
	HLABaseType* attribute = FindDataType(DataTypeToFind);
	if (attribute)
	{
		return DecodeDataType(*attribute, Reader);
	}
	else
	{
		//TODO: Notify of failure to decode data type
	}
}

HLADecodedValue UHLATypeDecoder::DecodeBasicDataType(const HLABasicType& BasicTypeToDecode, ByteReader& Reader)
{
	switch (BasicTypeToDecode.PrimitiveType)
	{
	case HLAPrimitiveType::FLOAT:
	{
		uint32_t temp = Reader.ReadUInt32(BasicTypeToDecode.BigEndian);

		float hlaFloat;
		std::memcpy(&hlaFloat, &temp, sizeof(hlaFloat));
		return HLADecodedValue{ hlaFloat };
	}
	case HLAPrimitiveType::DOUBLE:
	{
		uint64_t temp = Reader.ReadUInt64(BasicTypeToDecode.BigEndian);

		double hlaDouble;
		std::memcpy(&hlaDouble, &temp, sizeof(hlaDouble));
		return HLADecodedValue{ hlaDouble };
	}
	case HLAPrimitiveType::INT8:
	{
		return HLADecodedValue{ static_cast<int8_t>(Reader.ReadUInt8()) };
	}
	case HLAPrimitiveType::INT16:
	{
		return HLADecodedValue{ static_cast<int16_t>(Reader.ReadUInt16(BasicTypeToDecode.BigEndian)) };
	}
	case HLAPrimitiveType::INT32:
	{
		return HLADecodedValue{ static_cast<int32_t>(Reader.ReadUInt32(BasicTypeToDecode.BigEndian)) };
	}
	case HLAPrimitiveType::INT64:
	{
		return HLADecodedValue{ static_cast<int64_t>(Reader.ReadUInt64(BasicTypeToDecode.BigEndian)) };
	}
	case HLAPrimitiveType::UINT8:
	{
		return HLADecodedValue{ Reader.ReadUInt8() };
	}
	case HLAPrimitiveType::UINT16:
	{
		return HLADecodedValue{ Reader.ReadUInt16(BasicTypeToDecode.BigEndian) };
	}
	case HLAPrimitiveType::UINT32:
	{
		return HLADecodedValue{ Reader.ReadUInt32(BasicTypeToDecode.BigEndian) };
	}
	case HLAPrimitiveType::UINT64:
	{
		return HLADecodedValue{ Reader.ReadUInt64(BasicTypeToDecode.BigEndian) };
	}
	default:
		//TODO: Figure out what to do with unknown types...
		break;
	}
}

HLADecodedValue UHLATypeDecoder::DecodeSimpleDataType(const HLASimpleType& SimpleTypeToDecode, ByteReader& Reader)
{
	return DecodeBasicDataType(SimpleTypeToDecode.Representation, Reader);
}

HLADecodedValue UHLATypeDecoder::DecodeEnumDataType(const HLAEnumType& EnumTypeToDecode, ByteReader& Reader)
{
	return DecodeBasicDataType(EnumTypeToDecode.Representation, Reader);
}

HLADecodedValue UHLATypeDecoder::DecodeArrayDataType(const HLAArrayType& ArrayTypeToDecode, ByteReader& Reader)
{
	HLADecodedArray decodedArray;
	//TODO: Verify that Variable Arrays pass the number of array entries as part of the bytes...
	uint32_t arrayEntries = (ArrayTypeToDecode.IsVariableArray) ? Reader.ReadUInt32(true) : ArrayTypeToDecode.FixedArrayCardinality;
	
	if (arrayEntries < 0 || arrayEntries > 2147483647)
	{
		//TODO: Notify of array size out of scope
	}

	HLABaseType* arrayType = FindDataType(ArrayTypeToDecode.DataType);

	if (arrayType)
	{
		for (uint32_t i = 0; i < arrayEntries; ++i)
		{
			decodedArray.push_back(DecodeDataType(*arrayType, Reader));
		}
	}
	else
	{
		//TODO: Notify of failure to decode array data type
	}

	return HLADecodedValue{ decodedArray };
}

HLADecodedValue UHLATypeDecoder::DecodeFixedDataType(const HLAFixedType& FixedTypeToDecode, ByteReader& Reader)
{
	HLADecodedStruct decodedStruct;
	std::unordered_map<std::string_view, HLABaseType*> cachedFields;

	for (const HLAFixedField& field : FixedTypeToDecode.Fields)
	{
		std::string_view fieldDataType = field.DataType;

		if (const auto& cachedField = cachedFields.find(fieldDataType); cachedField != cachedFields.end())
		{
			decodedStruct[cachedField->second->Name] = DecodeDataType(*cachedField->second, Reader);
		}
		else
		{
			HLABaseType* fieldType = FindDataType(field.DataType);

			if (fieldType)
			{
				cachedFields[fieldDataType] = fieldType;
				decodedStruct[fieldType->Name] = DecodeDataType(*fieldType, Reader);
			}
			else
			{
				//TODO: Notify of failure to decode fixed data type
			}
		}
	}

	return HLADecodedValue{ decodedStruct };
}

HLADecodedValue UHLATypeDecoder::DecodeVariantDataType(const HLAVariantType& VariantTypeToDecode, ByteReader& Reader)
{
	HLADecodedValue decodedResult;

	if (const auto& enumTypeRegistryEntry = Registry.EnumTypes.find(VariantTypeToDecode.DataType); enumTypeRegistryEntry != Registry.EnumTypes.end())
	{
		//Decode the discriminator bytes
		HLADecodedValue enumDiscriminator = DecodeBasicDataType(enumTypeRegistryEntry->second.Representation, Reader);

		//Extract the primitive variant
		if (auto* primitive = std::get_if<HLADecodedPrimitive>(&enumDiscriminator.Value))
		{
			//Handle any underlying uint type
			std::visit([&](auto&& decodedEnumValue)
				{
					if (const auto& enumName = enumTypeRegistryEntry->second.EnumEntries.find(decodedEnumValue);
						enumName != enumTypeRegistryEntry->second.EnumEntries.end())
					{
						if (const auto& alternative = VariantTypeToDecode.Alternatives.find(enumName->second);
							alternative != VariantTypeToDecode.Alternatives.end())
						{
							decodedResult = FindAndDecodeDataType(alternative->second.DataType, Reader);
						}
					}
				}, *primitive);
		}
		else
		{
			//TODO: Notify of failure to decode discriminant
		}
	}
	else
	{
		//TODO: Notify of failure to decode variant data type
	}

	return decodedResult;
}