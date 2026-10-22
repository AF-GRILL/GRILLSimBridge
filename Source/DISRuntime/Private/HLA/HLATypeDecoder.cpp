// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLATypeDecoder.h"
#include "HLA/HLATypeRegistry.h"
#include "HLA/HLAEncodedElement.h"
#include "HLA/HLACustomBasicData.h"
#include "HLA/HLABridge.h"

#include <RTI/encoding/HLAfixedArray.h>
#include <RTI/encoding/HLAvariableArray.h>
#include <RTI/encoding/HLAfixedRecord.h>
#include <RTI/encoding/HLAvariantRecord.h>
#include <stdexcept>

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
		if (Type.CreateDataElement)
		{
			return Out.Adopt(Type.CreateDataElement());
		}
		else
		{
			const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(Type);
			return BuildDecodeElement(Registry, simpleType.Representation, Out);
		}
	}
	case HLATypeKind::ENUM:
	{
		if (Type.CreateDataElement)
		{
			return Out.Adopt(Type.CreateDataElement());
		}
		else
		{
			const HLAEnumType& enumType = static_cast<const HLAEnumType&>(Type);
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
			if (rti1516_2025::DataElement* elemPrototype = BuildDecodeElement(Registry, elemType, Out))
			{
				if (arrayType.IsVariableArray)
				{
					return Out.Make<rti1516_2025::HLAvariableArray>(*elemPrototype);
				}
				else
				{
					return Out.Make<rti1516_2025::HLAfixedArray>(*elemPrototype, arrayType.FixedArrayCardinality);
				}
			}
			else
			{
				UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to build decode element for the element %s of array record %s."), *arrayType.DataType, *arrayType.Name);
				return nullptr;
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
			if (rti1516_2025::DataElement* fieldElem = BuildDecodeElement(Registry, fieldType, Out))
			{
				record->appendElementPointer(fieldElem);
			}
			else
			{
				UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to build decode element for the field %s of fixed record %s."), *fieldType.Name, *fixedType.Name);
				return nullptr;
			}
		}
		return record;
	}
	case HLATypeKind::VARIANT_RECORD:
	{
		const HLAVariantType& variantType = static_cast<const HLAVariantType&>(Type);
		if (const auto* discrimEnum = Registry.EnumTypes.Find(variantType.DiscriminantDataType); discrimEnum && *discrimEnum)
		{
			const HLAEnumType& derefDiscrimEnum = **discrimEnum;
			if (rti1516_2025::DataElement* discrimPrototype = BuildDecodeElement(Registry, derefDiscrimEnum, Out))
			{
				auto* variantRecord = Out.Make<rti1516_2025::HLAvariantRecord>(*discrimPrototype);

				for (auto& altEntry : variantType.EnumToAlternatives)
				{
					const HLAVariantAlternative& alt = altEntry.Value;
					const HLABaseType& altType = Registry.FindDataType(alt.DataType);
					if (rti1516_2025::DataElement* altElem = BuildDecodeElement(Registry, altType, Out))
					{
						if (const int* enumValue = derefDiscrimEnum.EnumNameToValue.Find(altEntry.Key))
						{
							std::unique_ptr<rti1516_2025::DataElement> elem;
							if (derefDiscrimEnum.CreateDataElementFromValue)
							{
								elem = derefDiscrimEnum.CreateDataElementFromValue(static_cast<uint64_t>(*enumValue));
							}
							else if (derefDiscrimEnum.Representation.CreateDataElementFromValue)
							{
								elem = derefDiscrimEnum.Representation.CreateDataElementFromValue(static_cast<uint64_t>(*enumValue));
							}
							else
							{
								elem = MakeCustomBasicDataRuntime(derefDiscrimEnum.Representation.GetByteSize(), derefDiscrimEnum.Representation.BigEndian,
									derefDiscrimEnum.Representation.IsSigned(), static_cast<uint64_t>(*enumValue));
							}

							rti1516_2025::DataElement* elemPtr = Out.Adopt(std::move(elem));
							variantRecord->setVariantPointer(*elemPtr, altElem);
						}
						else
						{
							UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to find value for alternative enum %s for alternative %s in variant %s."), *altEntry.Key, *altEntry.Value.Name, *variantType.Name);
							return nullptr;
						}
					}
					else
					{
						UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to build decode element for the alternative %s of variant record %s."), *altType.Name, *variantType.Name);
						return nullptr;
					}
				}
				return variantRecord;
			}
			else
			{
				UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to build decode element for the discriminant %s of variant record %s."), *variantType.DiscriminantDataType, *variantType.Name);
				return nullptr;
			}
		}
		else
		{
			UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to find enum type %s for variant %s's discriminant type enum."), *variantType.DiscriminantDataType, *variantType.Name);
			return nullptr;
		}
	}
	}
	return nullptr;
}

UHLAValue* HLATypeDecoder::ExtractUHLAValue(const HLATypeRegistry& Registry, const HLABaseType& Type, const rti1516_2025::DataElement& Element)
{
	switch (Type.GetKind())
	{
	case HLATypeKind::BASIC:
	{
		UHLAValue* result = NewObject<UHLAValue>();
		if (Type.ExtractValueFromDataElement)
		{
			result->SetFromDataElementValue(Type.ExtractValueFromDataElement(Element));
		}
		else
		{
			const HLABasicType& basicType = static_cast<const HLABasicType&>(Type);

			const auto* customData = static_cast<const CustomDataElementExtension*>(&Element);
			HLADataElementValue dataElementValue = (basicType.IsSigned()) ? customData->getAsInt64() : customData->getAsUInt64();
			result->SetFromDataElementValue(dataElementValue);
		}

		return result;
	}
	case HLATypeKind::SIMPLE:
	{
		if (Type.ExtractValueFromDataElement)
		{
			UHLAValue* result = NewObject<UHLAValue>();
			result->SetFromDataElementValue(Type.ExtractValueFromDataElement(Element));
			return result;
		}
		else
		{
			const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(Type);
			return ExtractUHLAValue(Registry, simpleType.Representation, Element);
		}
	}
	case HLATypeKind::ENUM:
	{
		if (Type.ExtractValueFromDataElement)
		{
			UHLAValue* result = NewObject<UHLAValue>();
			result->SetFromDataElementValue(Type.ExtractValueFromDataElement(Element));
			return result;
		}
		else
		{
			const HLAEnumType& enumType = static_cast<const HLAEnumType&>(Type);
			return ExtractUHLAValue(Registry, enumType.Representation, Element);
		}
	}
	case HLATypeKind::ARRAY:
	{
		UHLAValue* result = NewObject<UHLAValue>();

		if (Type.ExtractValueFromDataElement)
		{
			result->SetFromDataElementValue(Type.ExtractValueFromDataElement(Element));
		}
		else
		{
			const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(Type);
			const HLABaseType& elemType = Registry.FindDataType(arrayType.DataType);

			FString stringValue;
			bool isFString = false;
			std::function<HLADataElementValue(const rti1516_2025::DataElement&)> ExtractCharacter;
			if (elemType.GetKind() == HLATypeKind::SIMPLE)
			{
				const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(elemType);
				isFString = simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR;

				if (isFString && elemType.ExtractValueFromDataElement)
				{
					ExtractCharacter = [&elemType](const rti1516_2025::DataElement& dataElem) { return elemType.ExtractValueFromDataElement(dataElem); };
				}
				else if (isFString)
				{
					if (simpleType.Representation.ExtractValueFromDataElement)
					{
						ExtractCharacter = [&simpleType](const rti1516_2025::DataElement& dataElem) { return simpleType.Representation.ExtractValueFromDataElement(dataElem); };
					}
					else
					{
						ExtractCharacter = [&simpleType](const rti1516_2025::DataElement& dataElem)
							{
								const auto* customData = static_cast<const CustomDataElementExtension*>(&dataElem);
								return (simpleType.Representation.IsSigned()) ? customData->getAsInt64() : customData->getAsUInt64();
							};
					}
				}
			}

			if (arrayType.IsVariableArray)
			{
				const auto& variableArray = static_cast<const rti1516_2025::HLAvariableArray&>(Element);
				if (isFString)
				{
					stringValue.Reserve(variableArray.size());

					for (size_t i = 0; i < variableArray.size(); ++i)
					{
						stringValue.Append(CoerceString(ExtractCharacter(variableArray.get(i))));
					}
				}
				else
				{
					for (size_t i = 0; i < variableArray.size(); ++i)
					{
						result->ArrayElements.Add(ExtractUHLAValue(Registry, elemType, variableArray.get(i)));
					}
				}
			}
			else
			{
				const auto& fixedArray = static_cast<const rti1516_2025::HLAfixedArray&>(Element);

				if (isFString)
				{
					stringValue.Reserve(fixedArray.size());

					for (size_t i = 0; i < fixedArray.size(); ++i)
					{
						stringValue.Append(CoerceString(ExtractCharacter(fixedArray.get(i))));
					}
				}
				else
				{
					for (size_t i = 0; i < fixedArray.size(); ++i)
					{
						result->ArrayElements.Add(ExtractUHLAValue(Registry, elemType, fixedArray.get(i)));
					}
				}
			}
			if (isFString)
			{
				stringValue.TrimToNullTerminator();
				result->SetFromString(stringValue);
			}
		}

		return result;
	}
	case HLATypeKind::FIXED_RECORD:
	{
		UHLAValue* result = NewObject<UHLAValue>();
		const HLAFixedType& fixedType = static_cast<const HLAFixedType&>(Type);
		const auto& record = static_cast<const rti1516_2025::HLAfixedRecord&>(Element);

		for (int32 i = 0; i < fixedType.Fields.Num(); ++i)
		{
			const HLABaseType& fieldType = Registry.FindDataType(fixedType.Fields[i].DataType);
			result->StructFields.Add(fixedType.Fields[i].Name, ExtractUHLAValue(Registry, fieldType, record.get(i)));
		}

		return result;
	}
	case HLATypeKind::VARIANT_RECORD:
	{
		UHLAValue* result = NewObject<UHLAValue>();
		const HLAVariantType& variantType = static_cast<const HLAVariantType&>(Type);
		const auto& variantRecord = static_cast<const rti1516_2025::HLAvariantRecord&>(Element);

		if (const auto* discrimEnum = Registry.EnumTypes.Find(variantType.DiscriminantDataType); discrimEnum && *discrimEnum)
		{
			const HLAEnumType& derefDiscrimEnum = **discrimEnum;

			if (derefDiscrimEnum.ExtractValueFromDataElement)
			{
				result->SetFromDataElementValue(derefDiscrimEnum.ExtractValueFromDataElement(variantRecord.getDiscriminant()));
			}
			else if (derefDiscrimEnum.Representation.ExtractValueFromDataElement)
			{
				result->SetFromDataElementValue(derefDiscrimEnum.Representation.ExtractValueFromDataElement(variantRecord.getDiscriminant()));
			}
			else
			{
				const auto* customData = static_cast<const CustomDataElementExtension*>(&variantRecord.getDiscriminant());

				HLADataElementValue dataElementValue = (derefDiscrimEnum.Representation.IsSigned()) ? customData->getAsInt64() : customData->getAsUInt64();
				result->SetFromDataElementValue(dataElementValue);
			}

			if (const FString* enumName = derefDiscrimEnum.EnumEntries.Find(result->AsInt64()))
			{
				if (const HLAVariantAlternative* alt = variantType.EnumToAlternatives.Find(*enumName))
				{
					const HLABaseType& altType = Registry.FindDataType(alt->DataType);
					result->StructFields.Add(alt->Name, ExtractUHLAValue(Registry, altType, variantRecord.getVariant()));
				}
			}
		}
		else
		{
			UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to find enum type %s for variant %s's discriminant type enum."), *variantType.DiscriminantDataType, *variantType.Name);
		}

		return result;
	}
	}

	return nullptr;
}

UHLAValue* HLATypeDecoder::FindAndDecodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const rti1516_2025::VariableLengthData& Data)
{
	try
	{
		const HLABaseType& Type = Registry.FindDataType(DataTypeToFind);

		FHLAEncodedElement Tree;
		Tree.Root = BuildDecodeElement(Registry, Type, Tree);

		if (!Tree.Root)
		{
			UE_LOG(LogHLATypeDecoder, Error, TEXT("Could not build a decoder for data type %s."), *DataTypeToFind);
			return nullptr;
		}

		auto result = HLASafeCall([&]()
			{
				Tree.Decode(Data);
			});

		if (!result.success)
		{
			UE_LOG(LogHLATypeDecoder, Error, TEXT("Decode data type failed due to %s!"), result.errorMessage);
			return nullptr;
		}

		return ExtractUHLAValue(Registry, Type, *Tree.Root);
	}
	catch (const std::runtime_error&)
	{
		UE_LOG(LogHLATypeDecoder, Error, TEXT("Failed to decode %s. Returning a null UHLAValue object."), *DataTypeToFind);
		return nullptr;
	}
}