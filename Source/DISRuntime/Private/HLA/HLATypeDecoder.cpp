// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLATypeDecoder.h"
#include "HLA/HLATypeRegistry.h"
#include "HLA/HLAEncodedElement.h"
#include "HLA/HLACustomBasicData.h"

#include <RTI/encoding/BasicDataElements.h>
#include <RTI/encoding/HLAfixedArray.h>
#include <RTI/encoding/HLAvariableArray.h>
#include <RTI/encoding/HLAfixedRecord.h>
#include <RTI/encoding/HLAvariantRecord.h>

DEFINE_LOG_CATEGORY(LogHLATypeDecoder);

rti1516_2025::DataElement* HLATypeDecoder::BuildDecodeElement(const HLATypeRegistry& Registry, const HLABaseType& Type, FHLAEncodedElement& Out)
{
	switch (Type.GetKind())
	{
	case HLATypeKind::BASIC:
	{
		const HLABasicType& basicType = static_cast<const HLABasicType&>(Type);

		std::unique_ptr<rti1516_2025::DataElement> elem = (Type.CreateDataElement)
			? Type.CreateDataElement()
			: MakeCustomBasicDataRuntime(basicType.GetByteSize(), basicType.BigEndian, basicType.IsSigned());

		return Out.Adopt(std::move(elem));
	}
	case HLATypeKind::SIMPLE:
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(Type);

		if (Type.CreateDataElement)
		{
			return Out.Adopt(Type.CreateDataElement());
		}
		else
		{
			return BuildDecodeElement(Registry, simpleType.Representation, Out);
		}
	}
	case HLATypeKind::ENUM:
	{
		const HLAEnumType& enumType = static_cast<const HLAEnumType&>(Type);

		if (Type.CreateDataElement)
		{
			return Out.Adopt(Type.CreateDataElement());
		}
		else
		{
			return BuildDecodeElement(Registry, enumType.Representation, Out);
		}
	}
	case HLATypeKind::ARRAY:
	{
		if (Type.CreateDataElement)
		{
			return Out.Adopt(Type.CreateDataElement());
		}
		else
		{
			const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(Type);
			const HLABaseType& elemType = Registry.FindDataType(arrayType.DataType);
			rti1516_2025::DataElement* elemPrototype = BuildDecodeElement(Registry, elemType, Out);

			if (arrayType.IsVariableArray)
			{
				return Out.Make<rti1516_2025::HLAvariableArray>(*elemPrototype);
			}
			else
			{
				return Out.Make<rti1516_2025::HLAfixedArray>(*elemPrototype, arrayType.FixedArrayCardinality);
			}
		}
	}
	case HLATypeKind::FIXED_RECORD:
	{
		const HLAFixedType& fixedType = static_cast<const HLAFixedType&>(Type);
		auto* record = Out.Make<rti1516_2025::HLAfixedRecord>();
		for (const HLAFixedField& field : fixedType.Fields)
		{
			const HLABaseType& fieldType = Registry.FindDataType(field.DataType);
			record->appendElementPointer(BuildDecodeElement(Registry, fieldType, Out));
		}
		return record;
	}
	case HLATypeKind::VARIANT_RECORD:
	{
		const HLAVariantType& variantType = static_cast<const HLAVariantType&>(Type);
		const HLAEnumType& discrimEnum = *Registry.EnumTypes.FindRef(variantType.DiscriminantDataType);
		rti1516_2025::DataElement* discrimPrototype = BuildDecodeElement(Registry, discrimEnum, Out);
		auto* variantRecord = Out.Make<rti1516_2025::HLAvariantRecord>(*discrimPrototype);

		for (auto& altEntry : variantType.EnumToAlternatives)
		{
			const HLAVariantAlternative& alt = altEntry.Value;
			const HLABaseType& altType = Registry.FindDataType(alt.DataType);
			rti1516_2025::DataElement* altElem = BuildDecodeElement(Registry, altType, Out);

			if (const int* enumValue = discrimEnum.EnumNameToValue.Find(altEntry.Key))
			{
				std::unique_ptr<rti1516_2025::DataElement> elem;
				if (discrimEnum.CreateDataElementFromValue)
				{
					elem = discrimEnum.CreateDataElementFromValue(static_cast<uint64_t>(*enumValue));
				}
				else if (discrimEnum.Representation.CreateDataElementFromValue)
				{
					elem = discrimEnum.Representation.CreateDataElementFromValue(static_cast<uint64_t>(*enumValue));
				}
				else
				{
					elem = MakeCustomBasicDataRuntime(discrimEnum.Representation.GetByteSize(), discrimEnum.Representation.BigEndian,
						discrimEnum.Representation.IsSigned(), static_cast<uint64_t>(*enumValue));
				}

				rti1516_2025::DataElement* elemPtr = Out.Adopt(std::move(elem));
				variantRecord->setVariantPointer(*elemPtr, altElem);
			}
		}
		return variantRecord;
	}
	}
	return nullptr;
}

UHLAValue* HLATypeDecoder::ExtractUHLAValue(const HLATypeRegistry& Registry, const HLABaseType& Type, const rti1516_2025::DataElement& Element)
{
	UHLAValue* result = NewObject<UHLAValue>();

	switch (Type.GetKind())
	{
	case HLATypeKind::BASIC:
	case HLATypeKind::SIMPLE:
	case HLATypeKind::ENUM:
		result->SetFromDataElementValue(Type.ExtractValueFromDataElement(Element));
		break;
	case HLATypeKind::ARRAY:
	{
		const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(Type);
		const HLABaseType& elemType = Registry.FindDataType(arrayType.DataType);

		if (arrayType.IsVariableArray)
		{
			const auto& variableArray = static_cast<const rti1516_2025::HLAvariableArray&>(Element);
			for (size_t i = 0; i < variableArray.size(); ++i)
			{
				result->ArrayElements.Add(ExtractUHLAValue(Registry, elemType, variableArray.get(i)));
			}
		}
		else
		{
			const auto& fixedArray = static_cast<const rti1516_2025::HLAfixedArray&>(Element);
			for (size_t i = 0; i < fixedArray.size(); ++i)
			{
				result->ArrayElements.Add(ExtractUHLAValue(Registry, elemType, fixedArray.get(i)));
			}
		}
		break;
	}
	case HLATypeKind::FIXED_RECORD:
	{
		const HLAFixedType& fixedType = static_cast<const HLAFixedType&>(Type);
		const auto& record = static_cast<const rti1516_2025::HLAfixedRecord&>(Element);

		for (int32 i = 0; i < fixedType.Fields.Num(); ++i)
		{
			const HLABaseType& fieldType = Registry.FindDataType(fixedType.Fields[i].DataType);
			result->StructFields.Add(fieldType.Name, ExtractUHLAValue(Registry, fieldType, record.get(i)));
		}
		break;
	}
	case HLATypeKind::VARIANT_RECORD:
	{
		const HLAVariantType& variantType = static_cast<const HLAVariantType&>(Type);
		const auto& variantRecord = static_cast<const rti1516_2025::HLAvariantRecord&>(Element);
		const HLAEnumType& discrimEnum = *Registry.EnumTypes.FindRef(variantType.DiscriminantDataType);

		result->SetFromDataElementValue(discrimEnum.ExtractValueFromDataElement(variantRecord.getDiscriminant()));

		if (const FString* enumName = discrimEnum.EnumEntries.Find(result->AsInt64()))
		{
			if (const HLAVariantAlternative* alt = variantType.EnumToAlternatives.Find(*enumName))
			{
				const HLABaseType& altType = Registry.FindDataType(alt->DataType);
				result->StructFields.Add(alt->Name, ExtractUHLAValue(Registry, altType, variantRecord.getVariant()));
			}
		}
		break;
	}
	}

	return result;
}

UHLAValue* HLATypeDecoder::FindAndDecodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const rti1516_2025::VariableLengthData& Data)
{
	try
	{
		const HLABaseType& Type = Registry.FindDataType(DataTypeToFind);

		FHLAEncodedElement Tree;
		Tree.Root = BuildDecodeElement(Registry, Type, Tree);
		Tree.Root->decode(Data);

		return ExtractUHLAValue(Registry, Type, *Tree.Root);
	}
	catch (std::runtime_error ex)
	{
		UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to find data type %s in the registry. Returning an empty UHLAValue object."), *DataTypeToFind);
		return nullptr;
	}
}