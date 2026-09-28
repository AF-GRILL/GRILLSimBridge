// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLATypeEncoder.h"
#include "DISRuntime.h"
#include "HLA/HLATypeRegistry.h"
#include "HLA/HLAEncodedElement.h"
#include "HLA/HLACustomBasicData.h"
#include "HLA/HLAStructFactory.h"
#include "HLA/HLATypeDecoder.h"
#include "HLA/HLABridge.h"

#include "StructUtils/InstancedStruct.h"

#include <RTI/encoding/BasicDataElements.h>
#include <RTI/encoding/HLAfixedArray.h>
#include <RTI/encoding/HLAvariableArray.h>
#include <RTI/encoding/HLAfixedRecord.h>
#include <RTI/encoding/HLAvariantRecord.h>

DEFINE_LOG_CATEGORY(LogHLATypeEncoder);

rti1516_2025::DataElement* HLATypeEncoder::BuildEncodeElement(const HLATypeRegistry& Registry, const HLABaseType& Type, const UHLAValue& Data, FHLAEncodedElement& Out)
{
	switch (Type.GetKind())
	{
	case HLATypeKind::BASIC:
	{
		const HLABasicType& basicType = static_cast<const HLABasicType&>(Type);

		std::unique_ptr<rti1516_2025::DataElement> elem;

		if (Type.CreateDataElementFromValue)
		{
			elem = Type.CreateDataElementFromValue(Data.AsRaw());
		}
		else if (basicType.PrimitiveType == HLAPrimitiveType::FLOAT || basicType.PrimitiveType == HLAPrimitiveType::DOUBLE)
		{
			//No predefined encoder AND it's not an integer. MakeCustomBasicDataRuntime fundamentally cannot represent this
			UE_LOG(LogHLATypeEncoder, Error, TEXT("No encoder registered for non-integer custom basic type '%s' -- cannot encode."), *basicType.Name);
			elem = nullptr;
		}
		else
		{
			elem = MakeCustomBasicDataRuntime(basicType.GetByteSize(), basicType.BigEndian,
				basicType.IsSigned(), basicType.IsSigned() ? static_cast<uint64_t>(CoerceInt(Data.AsRaw())) : CoerceUInt(Data.AsRaw()));
		}

		return Out.Adopt(std::move(elem));
	}
	case HLATypeKind::SIMPLE:
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(Type);

		if (Type.CreateDataElementFromValue)
		{
			return Out.Adopt(Type.CreateDataElementFromValue(Data.AsRaw()));
		}
		else
		{
			return BuildEncodeElement(Registry, simpleType.Representation, Data, Out);
		}
	}
	case HLATypeKind::ENUM:
	{
		const HLAEnumType& enumType = static_cast<const HLAEnumType&>(Type);

		if (Type.CreateDataElementFromValue)
		{
			return Out.Adopt(Type.CreateDataElementFromValue(Data.AsRaw()));
		}
		else
		{
			return BuildEncodeElement(Registry, enumType.Representation, Data, Out);
		}
	}
	case HLATypeKind::ARRAY:
	{
		if (Type.CreateDataElementFromValue)
		{
			return Out.Adopt(Type.CreateDataElementFromValue(Data.AsRaw()));
		}
		else
		{
			const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(Type);
			const HLABaseType& elemType = Registry.FindDataType(arrayType.DataType);
			rti1516_2025::DataElement* elemPrototype = HLATypeDecoder::BuildDecodeElement(Registry, elemType, Out);

			if (arrayType.IsVariableArray)
			{
				auto* encoded = Out.Make<rti1516_2025::HLAvariableArray>(*elemPrototype);
				for (int i = 0; i < Data.ArrayElements.Num(); ++i)
				{
					auto* entryEnc = BuildEncodeElement(Registry, elemType, *Data.ArrayElements[i], Out);
					encoded->addElementPointer(entryEnc);
				}

				return encoded;
			}
			else
			{
				auto* encoded = Out.Make<rti1516_2025::HLAfixedArray>(*elemPrototype, arrayType.FixedArrayCardinality);
				for (int i = 0; i < Data.ArrayElements.Num(); ++i)
				{
					auto* entryEnc = BuildEncodeElement(Registry, elemType, *Data.ArrayElements[i], Out);
					encoded->setElementPointer(i, entryEnc);
				}

				return encoded;
			}
		}
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
	{
		if (const auto& structInst = FDISRuntimeModule::Get().GetStructFactory().GetStructNameRegistry().Find(Type.Name); structInst)
		{
			FInstancedStruct Result;
			Result.InitializeAs(structInst->GetScriptStruct());
			structInst->AssignFromValue(Result.GetMutableMemory(), &Data);

			FHLAEncodedElement elem = structInst->FormEncodedElement(Result.GetMemory());
			Out.Adopt(std::move(elem));
			return elem.Root;
		}
		else
		{
			return nullptr;
		}
	}
	}
	return nullptr;
}

rti1516_2025::VariableLengthData HLATypeEncoder::FindAndEncodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const UHLAValue& Data)
{
	try
	{
		const HLABaseType& Type = Registry.FindDataType(DataTypeToFind);

		FHLAEncodedElement Tree;
		Tree.Root = BuildEncodeElement(Registry, Type, Data, Tree);

		auto result = HLASafeCall<rti1516_2025::VariableLengthData>([&]()
			{
				return Tree.Encode();
			});

		if (!result.result.success)
		{
			UE_LOG(LogHLATypeEncoder, Error, TEXT("Encode data type failed due to %s!"), result.result.errorMessage);
			return rti1516_2025::VariableLengthData();
		}

		return result.value;
	}
	catch (std::runtime_error ex)
	{
		UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to find data type %s in the registry. Returning an empty VariableLengthData."), *DataTypeToFind);
		return rti1516_2025::VariableLengthData();
	}
}