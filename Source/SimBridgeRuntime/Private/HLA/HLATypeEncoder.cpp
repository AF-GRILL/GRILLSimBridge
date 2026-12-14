// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLATypeEncoder.h"

//Project headers
#include "HLA/HLABridge.h"
#include "HLA/HLACustomBasicData.h"
#include "HLA/HLAEncodedElement.h"
#include "HLA/HLAStructFactory.h"
#include "HLA/HLATypeRegistry.h"
#include "HLA/HLATypeDecoder.h"

//Unreal Engine headers
#include "StructUtils/InstancedStruct.h"

//Third party headers
#include <RTI/encoding/HLAfixedArray.h>
#include <RTI/encoding/HLAvariableArray.h>

//Standard library headers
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

		//If basic type was predefined, use its CreateDataElementFromValue. Otherwise make a custom basic data type
		if (Type.CreateDataElementFromValue)
		{
			elem = Type.CreateDataElementFromValue(Data.AsRaw());
		}
		else
		{
			//Otherwise it's a custom data type
			if (basicType.PrimitiveType == HLAPrimitiveType::FLOAT || basicType.PrimitiveType == HLAPrimitiveType::DOUBLE)
			{
				//MakeCustomBasicDataRuntime fundamentally cannot represent non integer types
				UE_LOG(LogHLATypeEncoder, Error, TEXT("No encoder registered for non-integer custom basic type '%s' -- cannot encode."), *basicType.Name);
				return nullptr;
			}

			elem = MakeCustomBasicDataRuntime(basicType.GetByteSize(), basicType.BigEndian,
				basicType.IsSigned(), basicType.IsSigned() ? static_cast<uint64_t>(CoerceInt(Data.AsRaw())) : CoerceUInt(Data.AsRaw()));
		}

		return Out.Adopt(std::move(elem));
	}
	case HLATypeKind::SIMPLE:
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(Type);

		//If simple type was predefined, use its CreateDataElementFromValue
		if (Type.CreateDataElementFromValue)
		{
			return Out.Adopt(Type.CreateDataElementFromValue(Data.AsRaw()));
		}
		else
		{
			//Otherwise recurse into its representation basic data type
			return BuildEncodeElement(Registry, simpleType.Representation, Data, Out);
		}
	}
	case HLATypeKind::ENUM:
	{
		const HLAEnumType& enumType = static_cast<const HLAEnumType&>(Type);

		//If enum type was predefined, use its CreateDataElementFromValue
		if (Type.CreateDataElementFromValue)
		{
			return Out.Adopt(Type.CreateDataElementFromValue(Data.AsRaw()));
		}
		else
		{
			//Otherwise recurse into its representation basic data type
			return BuildEncodeElement(Registry, enumType.Representation, Data, Out);
		}
	}
	case HLATypeKind::ARRAY:
	{
		//If array type was predefined, use its CreateDataElementFromValue
		if (Type.CreateDataElementFromValue)
		{
			return Out.Adopt(Type.CreateDataElementFromValue(Data.AsRaw()));
		}
		else
		{
			const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(Type);
			const HLABaseType& elemType = Registry.FindDataType(arrayType.DataType);
			//Get the decode data element tree of the array's elements
			if (rti1516_2025::DataElement* elemPrototype = HLATypeDecoder::BuildDecodeElement(Registry, elemType, Out))
			{
				//Strings are stored in Array Types, but stored as FStrings in C++
				bool isFString = false;
				bool wideString = false;
				if (elemType.GetKind() == HLATypeKind::SIMPLE)
				{
					const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(elemType);
					isFString = simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR;
					wideString = simpleType.Representation.Semantic == HLASemantic::WCHAR;
				}

				//Lambda function for generating DataElement for chars
				auto MakeCharElement = [&](TCHAR Ch) -> rti1516_2025::DataElement*
					{
						if (!wideString && Ch > 127)
						{
							UE_LOG(LogHLATypeEncoder, Error, TEXT("Non-ASCII character U+%04X in an ASCII string; replacing with '?'."), static_cast<uint32>(Ch));
							Ch = TEXT('?');
						}
						const HLADataElementValue value = FString::Chr(Ch);

						//If array element data type was predefined, use its CreateDataElementFromValue
						if (elemType.CreateDataElementFromValue)
						{
							return Out.Adopt(elemType.CreateDataElementFromValue(value));
						}
						//Otherwise if it is a simple type, check if its representation is predefined and use its CreateDataElementFromValue
						else if (elemType.GetKind() == HLATypeKind::SIMPLE)
						{
							const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(elemType);

							if (simpleType.Representation.CreateDataElementFromValue)
							{
								return Out.Adopt(simpleType.Representation.CreateDataElementFromValue(value));
							}
						}

						return nullptr;
					};
				
				//Create array type based on if its fixed or variable
				if (arrayType.IsVariableArray)
				{
					auto* encoded = Out.Make<rti1516_2025::HLAvariableArray>(*elemPrototype);
					if (isFString)
					{
						//Iterate over every character in the string and generate the DataElement for it
						for (TCHAR entry : Data.AsString())
						{
							if (rti1516_2025::DataElement* elem = MakeCharElement(entry))
							{
								encoded->addElementPointer(elem);
							}
							else
							{
								UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to encode array element %s for variable array type %s."), *elemType.Name, *arrayType.Name);
								return nullptr;
							}
						}
					}
					else
					{
						//Otherwise iterate over every array element field and build the DataElement for it.
						for (int i = 0; i < Data.ArrayElements.Num(); ++i)
						{
							if (Data.ArrayElements[i])
							{
								if (rti1516_2025::DataElement* elem = BuildEncodeElement(Registry, elemType, *Data.ArrayElements[i], Out))
								{
									encoded->addElementPointer(elem);
								}
								else
								{
									UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to encode array element %s for variable array type %s."), *elemType.Name, *arrayType.Name);
									return nullptr;
								}
							}
							else
							{
								UE_LOG(LogHLATypeEncoder, Error, TEXT("UHLAValue contains a null ArrayElement entry. Failed to encode element %s for variable array type %s."), *elemType.Name, *arrayType.Name);
								return nullptr;
							}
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
						//Iterate over every character in the string and generate the DataElement for it
						FString entry = Data.AsString();

						//Chop off any part of the string that goes beyond the cardinality of this array
						if (entry.Len() > cardinality)
						{
							UE_LOG(LogHLATypeEncoder, Error, TEXT("String of length %d truncated to fixed cardinality %d for type %s."), entry.Len(), cardinality, *Type.Name);
						}

						//Iterate over characters in the string and generate the DataElement for it
						for (int i = 0; i < cardinality; ++i)
						{
							if (rti1516_2025::DataElement* elem = MakeCharElement(i < entry.Len() ? entry[i] : TEXT('\0')))
							{
								encoded->setElementPointer(i, elem);
							}
							else
							{
								UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to encode array element %s for fixed array type %s."), *elemType.Name, *arrayType.Name);
								return nullptr;
							}
						}
					}
					else
					{
						//Chop off any part of the data that goes beyond the cardinality of this array
						if (Data.ArrayElements.Num() > cardinality)
						{
							UE_LOG(LogHLATypeEncoder, Error, TEXT("Array elements have been truncated to fixed cardinality %d for type %s."), cardinality, *Type.Name);
						}

						//Otherwise iterate over every array element field and build the DataElement for it.
						for (int i = 0; i < cardinality; ++i)
						{
							if (i < Data.ArrayElements.Num() && Data.ArrayElements[i])
							{
								if (rti1516_2025::DataElement* elem = BuildEncodeElement(Registry, elemType, *Data.ArrayElements[i], Out))
								{
									encoded->setElementPointer(i, elem);
								}
								else
								{
									UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to encode array element %s for fixed array type %s."), *elemType.Name, *arrayType.Name);
									return nullptr;
								}
							}
							else if (!Data.ArrayElements[i])
							{
								UE_LOG(LogHLATypeEncoder, Error, TEXT("UHLAValue contains a null ArrayElement entry. Failed to encode element %s for fixed array type %s."), *elemType.Name, *arrayType.Name);
								return nullptr;
							}
						}
					}

					return encoded;
				}
			}
			else
			{
				UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to build decode element for the element %s of array record %s."), *arrayType.DataType, *arrayType.Name);
				return nullptr;
			}
		}
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
	{
		//Locate struct in the struct factory, initialize it with its AssignFromValue function using the provided UHLAValue, and encode it using its FormEncodedElement function
		if (const auto* structInst = UHLAStructFactory::Get().GetStructNameRegistry().Find(Type.Name))
		{
			FInstancedStruct Result;
			Result.InitializeAs(structInst->GetScriptStruct());
			structInst->AssignFromValue(Result.GetMutableMemory(), &Data);

			FHLAEncodedElement elem = structInst->FormEncodedElement(Result.GetMemory());

			if (!elem.Root)
			{
				UE_LOG(LogHLATypeEncoder, Error, TEXT("Struct of name %s within the struct factory failed to build a valid FHLAEncodedElement in its FormEncodedElement function."), *Type.Name);
				return nullptr;
			}

			rti1516_2025::DataElement* elemRootPtr = elem.Root;
			Out.Adopt(std::move(elem));
			return elemRootPtr;
		}
		else
		{
			UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to find struct of name %s within the struct factory."), *Type.Name);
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

		if (!Tree.Root)
		{
			UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to encode data type %s. Returning an empty VariableLengthData."), *DataTypeToFind);
			return rti1516_2025::VariableLengthData();
		}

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
		UE_LOG(LogHLATypeEncoder, Error, TEXT("Failed to encode %s. Returning an empty VariableLengthData."), *DataTypeToFind);
		return rti1516_2025::VariableLengthData();
	}
}