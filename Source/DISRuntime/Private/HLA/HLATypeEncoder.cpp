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

#include <RTI/encoding/HLAfixedArray.h>
#include <RTI/encoding/HLAvariableArray.h>
#include <stdexcept>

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
			if (rti1516_2025::DataElement* elemPrototype = HLATypeDecoder::BuildDecodeElement(Registry, elemType, Out))
			{
				bool isFString = false;
				bool wideString = false;
				if (elemType.GetKind() == HLATypeKind::SIMPLE)
				{
					const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(elemType);
					isFString = simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR;
					wideString = simpleType.Representation.Semantic == HLASemantic::WCHAR;
				}

				auto MakeCharElement = [&](TCHAR Ch) -> rti1516_2025::DataElement*
					{
						if (!wideString && Ch > 127)
						{
							UE_LOG(LogHLATypeEncoder, Warning, TEXT("Non-ASCII character U+%04X in an ASCII string; replacing with '?'."), static_cast<uint32>(Ch));
							Ch = TEXT('?');
						}
						const HLADataElementValue value = FString::Chr(Ch);
						auto& create = elemType.CreateDataElementFromValue
							? elemType.CreateDataElementFromValue
							: static_cast<const HLASimpleType&>(elemType).Representation.CreateDataElementFromValue;
						return Out.Adopt(create(value));
					};

				if (arrayType.IsVariableArray)
				{
					auto* encoded = Out.Make<rti1516_2025::HLAvariableArray>(*elemPrototype);
					if (isFString)
					{
						for (TCHAR entry : Data.AsString())
						{
							encoded->addElementPointer(MakeCharElement(entry));
						}
					}
					else
					{
						for (int i = 0; i < Data.ArrayElements.Num(); ++i)
						{
							auto* entryEnc = (Data.ArrayElements[i]) ? BuildEncodeElement(Registry, elemType, *Data.ArrayElements[i], Out) : nullptr;
							encoded->addElementPointer(entryEnc);
						}
					}

					return encoded;
				}
				else
				{
					const int32 cardinality = arrayType.FixedArrayCardinality;
					auto* encoded = Out.Make<rti1516_2025::HLAfixedArray>(*elemPrototype, cardinality);
					if (isFString)
					{
						FString entry = Data.AsString();

						if (entry.Len() > cardinality)
						{
							UE_LOG(LogHLATypeEncoder, Warning, TEXT("String of length %d truncated to fixed cardinality %d for type '%s'."), entry.Len(), cardinality, *Type.Name);
						}

						for (int i = 0; i < cardinality; ++i)
						{
							encoded->setElementPointer(i, MakeCharElement(i < entry.Len() ? entry[i] : TEXT('\0')));
						}
					}
					else
					{
						if (Data.ArrayElements.Num() > cardinality)
						{
							UE_LOG(LogHLATypeEncoder, Warning, TEXT("Array elements have been truncated to fixed cardinality %d for type '%s'."), cardinality, *Type.Name);
						}

						for (int i = 0; i < cardinality; ++i)
						{
							//TODO: Do I always need to fill out the array to cardinality? If so, how should I handle cases where the user doesn't provide enough? Is nullptr fine?
							auto* entryEnc = (i < Data.ArrayElements.Num() && Data.ArrayElements[i]) ? BuildEncodeElement(Registry, elemType, *Data.ArrayElements[i], Out) : nullptr;
							encoded->setElementPointer(i, entryEnc);
						}
					}

					return encoded;
				}
			}
			else
			{
				return nullptr;
			}
		}
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
	{
		if (const auto* structInst = FDISRuntimeModule::Get().GetStructFactory().GetStructNameRegistry().Find(Type.Name))
		{
			FInstancedStruct Result;
			Result.InitializeAs(structInst->GetScriptStruct());
			structInst->AssignFromValue(Result.GetMutableMemory(), &Data);

			FHLAEncodedElement elem = structInst->FormEncodedElement(Result.GetMemory());
			rti1516_2025::DataElement* elemRootPtr = elem.Root;
			Out.Adopt(std::move(elem));
			return elemRootPtr;
		}
		else
		{
			UE_LOG(LogHLATypeEncoder, Warning, TEXT("Failed to find struct of name %s within the struct factory."), *Type.Name);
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
	catch (const std::runtime_error&)
	{
		UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to find data type %s in the registry. Returning an empty VariableLengthData."), *DataTypeToFind);
		return rti1516_2025::VariableLengthData();
	}
}