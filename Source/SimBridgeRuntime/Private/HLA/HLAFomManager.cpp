// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAFomManager.h"

//Unreal Engine headers
#include "Containers/Ticker.h"
#include "Internationalization/Regex.h"
#include "Misc/MessageDialog.h"

//Third party headers
#include <RTI/encoding/DataElement.h>
#include <RTI/encoding/BasicDataElements.h>
#include <RTI/encoding/HLAopaqueData.h>

//Standard library headers
#include <functional>

DEFINE_LOG_CATEGORY(LogFomManager);

HLAFomManager::HLAFomManager()
{
	Registry = std::make_unique<HLATypeRegistry>();
	CodeGenerator = std::make_unique<HLACodeGenerator>();
}

void HLAFomManager::InitializeBasicDataTypes()
{
	//Builds an HLABasicType from the given metadata and registers it by name in the BasicTypes map.
	//  - createDataElement: Creates a default-valued rti1516_2025::DataElement representation
	//  - createFromValue: Creates a rti1516_2025::DataElement representation from the given HLADataElementValue
	//  - extractValue: Reads the value back out of an rti1516_2025::DataElement
	auto add = [&](FString name, HLAPrimitiveType primitiveType, HLASemantic semantic, int bitSize, bool bigEndian,
		std::function<std::unique_ptr<rti1516_2025::DataElement>()> createDataElement,
		std::function<std::unique_ptr<rti1516_2025::DataElement>(const HLADataElementValue&)> createFromValue,
		std::function<HLADataElementValue(const rti1516_2025::DataElement&)> extractValue)
		{
			HLABasicType newType;
			newType.Name = name;
			newType.BitSize = bitSize;
			newType.BigEndian = bigEndian;
			newType.PrimitiveType = primitiveType;
			newType.Semantic = semantic;
			newType.DataElementClassName = FString::Printf(TEXT("rti1516_2025::%s"), *name);
			newType.CreateDataElement = std::move(createDataElement);
			newType.CreateDataElementFromValue = std::move(createFromValue);
			newType.ExtractValueFromDataElement = std::move(extractValue);

			Registry->BasicTypes.Add(name, MakeShared<HLABasicType>(newType));
		};
	//All float types predefined in the IEEE HLA documentation
	add("HLAfloat32BE", HLAPrimitiveType::FLOAT, HLASemantic::NONE, 32, true,
		[] { return std::make_unique<rti1516_2025::HLAfloat32BE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAfloat32BE>(static_cast<float>(CoerceDouble(v))); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<double>(static_cast<const rti1516_2025::HLAfloat32BE&>(e).get()); });
	add("HLAfloat32LE", HLAPrimitiveType::FLOAT, HLASemantic::NONE, 32, false,
		[] { return std::make_unique<rti1516_2025::HLAfloat32LE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAfloat32LE>(static_cast<float>(CoerceDouble(v))); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<double>(static_cast<const rti1516_2025::HLAfloat32LE&>(e).get()); });
	add("HLAfloat64BE", HLAPrimitiveType::DOUBLE, HLASemantic::NONE, 64, true,
		[] { return std::make_unique<rti1516_2025::HLAfloat64BE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAfloat64BE>(CoerceDouble(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<double>(static_cast<const rti1516_2025::HLAfloat64BE&>(e).get()); });
	add("HLAfloat64LE", HLAPrimitiveType::DOUBLE, HLASemantic::NONE, 64, false,
		[] { return std::make_unique<rti1516_2025::HLAfloat64LE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAfloat64LE>(CoerceDouble(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<double>(static_cast<const rti1516_2025::HLAfloat64LE&>(e).get()); });

	//All int types predefined in the IEEE HLA documentation
	add("HLAinteger16BE", HLAPrimitiveType::INT16, HLASemantic::NONE, 16, true,
		[] { return std::make_unique<rti1516_2025::HLAinteger16BE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAinteger16BE>(CoerceInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<int64_t>(static_cast<const rti1516_2025::HLAinteger16BE&>(e).get()); });
	add("HLAinteger16LE", HLAPrimitiveType::INT16, HLASemantic::NONE, 16, false,
		[] { return std::make_unique<rti1516_2025::HLAinteger16LE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAinteger16LE>(CoerceInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<int64_t>(static_cast<const rti1516_2025::HLAinteger16LE&>(e).get()); });
	add("HLAinteger32BE", HLAPrimitiveType::INT32, HLASemantic::NONE, 32, true,
		[] { return std::make_unique<rti1516_2025::HLAinteger32BE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAinteger32BE>(CoerceInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<int64_t>(static_cast<const rti1516_2025::HLAinteger32BE&>(e).get()); });
	add("HLAinteger32LE", HLAPrimitiveType::INT32, HLASemantic::NONE, 32, false,
		[] { return std::make_unique<rti1516_2025::HLAinteger32LE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAinteger32LE>(CoerceInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<int64_t>(static_cast<const rti1516_2025::HLAinteger32LE&>(e).get()); });
	add("HLAinteger64BE", HLAPrimitiveType::INT64, HLASemantic::NONE, 64, true,
		[] { return std::make_unique<rti1516_2025::HLAinteger64BE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAinteger64BE>(CoerceInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<int64_t>(static_cast<const rti1516_2025::HLAinteger64BE&>(e).get()); });
	add("HLAinteger64LE", HLAPrimitiveType::INT64, HLASemantic::NONE, 64, false,
		[] { return std::make_unique<rti1516_2025::HLAinteger64LE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAinteger64LE>(CoerceInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<int64_t>(static_cast<const rti1516_2025::HLAinteger64LE&>(e).get()); });

	//All uint types predefined in the IEEE HLA documentation
	add("HLAunsignedInteger8", HLAPrimitiveType::UINT8, HLASemantic::NONE, 8, false,
		[] { return std::make_unique<rti1516_2025::HLAunsignedInteger8>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAunsignedInteger8>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<const rti1516_2025::HLAunsignedInteger8&>(e).get()); });
	add("HLAunsignedInteger16BE", HLAPrimitiveType::UINT16, HLASemantic::NONE, 16, true,
		[] { return std::make_unique<rti1516_2025::HLAunsignedInteger16BE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAunsignedInteger16BE>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<const rti1516_2025::HLAunsignedInteger16BE&>(e).get()); });
	add("HLAunsignedInteger16LE", HLAPrimitiveType::UINT16, HLASemantic::NONE, 16, false,
		[] { return std::make_unique<rti1516_2025::HLAunsignedInteger16LE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAunsignedInteger16LE>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<const rti1516_2025::HLAunsignedInteger16LE&>(e).get()); });
	add("HLAunsignedInteger32BE", HLAPrimitiveType::UINT32, HLASemantic::NONE, 32, true,
		[] { return std::make_unique<rti1516_2025::HLAunsignedInteger32BE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAunsignedInteger32BE>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<const rti1516_2025::HLAunsignedInteger32BE&>(e).get()); });
	add("HLAunsignedInteger32LE", HLAPrimitiveType::UINT32, HLASemantic::NONE, 32, false,
		[] { return std::make_unique<rti1516_2025::HLAunsignedInteger32LE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAunsignedInteger32LE>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<const rti1516_2025::HLAunsignedInteger32LE&>(e).get()); });
	add("HLAunsignedInteger64BE", HLAPrimitiveType::UINT64, HLASemantic::NONE, 64, true,
		[] { return std::make_unique<rti1516_2025::HLAunsignedInteger64BE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAunsignedInteger64BE>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<const rti1516_2025::HLAunsignedInteger64BE&>(e).get()); });
	add("HLAunsignedInteger64LE", HLAPrimitiveType::UINT64, HLASemantic::NONE, 64, false,
		[] { return std::make_unique<rti1516_2025::HLAunsignedInteger64LE>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAunsignedInteger64LE>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<const rti1516_2025::HLAunsignedInteger64LE&>(e).get()); });

	//All octet types predefined in the IEEE HLA documentation
	add("HLAoctet", HLAPrimitiveType::UINT8, HLASemantic::OCTET, 8, true,
		[] { return std::make_unique<rti1516_2025::HLAoctet>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAoctet>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<uint8_t>(static_cast<const rti1516_2025::HLAoctet&>(e).get())); });
	add("HLAoctetPairBE", HLAPrimitiveType::UINT16, HLASemantic::OCTET, 16, true,
		[] { return std::make_unique<rti1516_2025::HLAoctetPairBE>(); },
		[](const HLADataElementValue& v)
		{
			//OctetPair stores the bytes in wire order, so BE puts the high byte first
			uint16_t Val = static_cast<uint16_t>(CoerceUInt(v));
			rti1516_2025::OctetPair Pair(static_cast<rti1516_2025::Octet>((Val >> 8) & 0xFF), static_cast<rti1516_2025::Octet>(Val & 0xFF));
			return std::make_unique<rti1516_2025::HLAoctetPairBE>(Pair);
		},
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue
		{
			//OctetPair stores the bytes in wire order, so BE puts the high byte first
			const auto& Pair = static_cast<const rti1516_2025::HLAoctetPairBE&>(e).get();

			const uint16_t Hi = static_cast<uint8_t>(Pair.first);
			const uint16_t Lo = static_cast<uint8_t>(Pair.second);
			return static_cast<uint64_t>((Hi << 8) | Lo);
		});
	add("HLAoctetPairLE", HLAPrimitiveType::UINT16, HLASemantic::OCTET, 16, false,
		[] { return std::make_unique<rti1516_2025::HLAoctetPairLE>(); },
		[](const HLADataElementValue& v)
		{
			//OctetPair stores the bytes in wire order, so LE puts the low byte first
			uint16_t Val = static_cast<uint16_t>(CoerceUInt(v));
			rti1516_2025::OctetPair Pair(static_cast<rti1516_2025::Octet>(Val & 0xFF), static_cast<rti1516_2025::Octet>((Val >> 8) & 0xFF));
			return std::make_unique<rti1516_2025::HLAoctetPairLE>(Pair);
		},
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue
		{
			//OctetPair stores the bytes in wire order, so LE puts the low byte first
			const auto& Pair = static_cast<const rti1516_2025::HLAoctetPairLE&>(e).get();

			const uint16_t Lo = static_cast<uint8_t>(Pair.first);
			const uint16_t Hi = static_cast<uint8_t>(Pair.second);
			return static_cast<uint64_t>((Hi << 8) | Lo);
		});
}

void HLAFomManager::InitializeSimpleDataTypes()
{
	//Builds an HLASimpleType from the given metadata and registers it by name in the SimpleTypes map.
	//  - createDataElement: Creates a default-valued rti1516_2025::DataElement representation
	//  - createFromValue: Creates a rti1516_2025::DataElement representation from the given HLADataElementValue
	//  - extractValue: Reads the value back out of an rti1516_2025::DataElement
	auto add = [&](FString name, FString representation, HLASemantic semantic,
		std::function<std::unique_ptr<rti1516_2025::DataElement>()> createDataElement = {},
		std::function<std::unique_ptr<rti1516_2025::DataElement>(const HLADataElementValue&)> createFromValue = {},
		std::function<HLADataElementValue(const rti1516_2025::DataElement&)> extractValue = {})
		{
			HLASimpleType newType;
			newType.Name = name;
			newType.DataElementClassName = (createDataElement) ? FString::Printf(TEXT("rti1516_2025::%s"), *name) : TEXT("");
			newType.CreateDataElement = std::move(createDataElement);
			newType.CreateDataElementFromValue = std::move(createFromValue);
			newType.ExtractValueFromDataElement = std::move(extractValue);

			if (const auto* basicData = Registry->BasicTypes.Find(representation); basicData && *basicData)
			{
				newType.Representation = **basicData;
				newType.Representation.Semantic = semantic;
			}

			Registry->SimpleTypes.Add(name, MakeShared<HLASimpleType>(newType));
		};

	//All simple types predefined in the IEEE HLA documentation
	add("HLAbyte", "HLAoctet", HLASemantic::OCTET,
		[] { return std::make_unique<rti1516_2025::HLAbyte>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAbyte>(CoerceUInt(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<uint64_t>(static_cast<uint8_t>(static_cast<const rti1516_2025::HLAbyte&>(e).get())); });
	add("HLAASCIIchar", "HLAoctet", HLASemantic::CHAR,
		[] { return std::make_unique<rti1516_2025::HLAASCIIchar>(); },
		[](const HLADataElementValue& v)
		{
			FString Str = CoerceString(v);
			char C = (Str.Len() > 0) ? static_cast<char>(Str[0]) : '\0';
			return std::make_unique<rti1516_2025::HLAASCIIchar>(C);
		},
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue
		{
			char C = static_cast<const rti1516_2025::HLAASCIIchar&>(e).get();
			return FString::Chr(static_cast<TCHAR>(C));
		});
	add("HLAunicodeChar", "HLAoctetPairBE", HLASemantic::WCHAR,
		[] { return std::make_unique<rti1516_2025::HLAunicodeChar>(); },
		[](const HLADataElementValue& v)
		{
			FString Str = CoerceString(v);
			wchar_t C = (Str.Len() > 0) ? static_cast<wchar_t>(Str[0]) : L'\0';
			return std::make_unique<rti1516_2025::HLAunicodeChar>(C);
		},
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue
		{
			wchar_t C = static_cast<const rti1516_2025::HLAunicodeChar&>(e).get();
			return FString::Chr(static_cast<TCHAR>(C));
		});
	add("HLAinteger64Time", "HLAinteger64BE", HLASemantic::NONE);
	add("HLAfloat64Time", "HLAfloat64BE", HLASemantic::NONE);
}

void HLAFomManager::InitializeEnumDataTypes()
{
	//Builds an HLAEnumType from the given metadata and registers it by name in the EnumTypes map.
	//  - createDataElement: Creates a default-valued rti1516_2025::DataElement representation
	//  - createFromValue: Creates a rti1516_2025::DataElement representation from the given HLADataElementValue
	//  - extractValue: Reads the value back out of an rti1516_2025::DataElement
	auto add = [&](FString name, FString representation, TMap<int, FString> enumEntries,
		std::function<std::unique_ptr<rti1516_2025::DataElement>()> createDataElement,
		std::function<std::unique_ptr<rti1516_2025::DataElement>(const HLADataElementValue&)> createFromValue,
		std::function<HLADataElementValue(const rti1516_2025::DataElement&)> extractValue)
		{
			HLAEnumType newType;
			newType.Name = name;
			newType.DataElementClassName = FString::Printf(TEXT("rti1516_2025::%s"), *name);
			newType.CreateDataElement = std::move(createDataElement);
			newType.CreateDataElementFromValue = std::move(createFromValue);
			newType.ExtractValueFromDataElement = std::move(extractValue);

			if (const auto* basicData = Registry->BasicTypes.Find(representation); basicData && *basicData)
			{
				newType.Representation = **basicData;
			}

			newType.EnumEntries = enumEntries;

			Registry->EnumTypes.Add(name, MakeShared<HLAEnumType>(newType));
		};

	//All enum types predefined in the IEEE HLA documentation
	add("HLAboolean", "HLAinteger32BE", TMap<int, FString>{{0, "HLAfalse"}, { 1, "HLAtrue" }},
		[] { return std::make_unique<rti1516_2025::HLAboolean>(); },
		[](const HLADataElementValue& v) { return std::make_unique<rti1516_2025::HLAboolean>(CoerceBool(v)); },
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return static_cast<const rti1516_2025::HLAboolean&>(e).get(); });
}

void HLAFomManager::InitializeArrayDataTypes()
{
	//Builds an HLAArrayType from the given metadata and registers it by name in the ArrayTypes map.
	//  - createDataElement: Creates a default-valued rti1516_2025::DataElement representation
	//  - createFromValue: Creates a rti1516_2025::DataElement representation from the given HLADataElementValue
	//  - extractValue: Reads the value back out of an rti1516_2025::DataElement
	auto add = [&](FString name, FString dataType, bool isVariableArray,
		std::function<std::unique_ptr<rti1516_2025::DataElement>()> createDataElement = {},
		std::function<std::unique_ptr<rti1516_2025::DataElement>(const HLADataElementValue&)> createFromValue = {},
		std::function<HLADataElementValue(const rti1516_2025::DataElement&)> extractValue = {}, uint32_t arrayCardinality = 0)
		{
			HLAArrayType newType;
			newType.Name = name;
			newType.DataType = dataType;
			newType.IsVariableArray = isVariableArray;
			newType.FixedArrayCardinality = arrayCardinality;
			newType.DataElementClassName = (createDataElement) ? FString::Printf(TEXT("rti1516_2025::%s"), *name) : TEXT("");
			newType.CreateDataElement = std::move(createDataElement);
			newType.CreateDataElementFromValue = std::move(createFromValue);
			newType.ExtractValueFromDataElement = std::move(extractValue);

			Registry->ArrayTypes.Add(name, MakeShared<HLAArrayType>(newType));
		};

	//All array types predefined in the IEEE HLA documentation
	add("HLAASCIIstring", "HLAASCIIchar", true,
		[] { return std::make_unique<rti1516_2025::HLAASCIIstring>(); },
		[](const HLADataElementValue& v)
		{
			FString Str = CoerceString(v);
			return std::make_unique<rti1516_2025::HLAASCIIstring>(std::string(TCHAR_TO_UTF8(*Str)));
		},
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return UTF8_TO_TCHAR(static_cast<const rti1516_2025::HLAASCIIstring&>(e).get().c_str()); });
	add("HLAunicodeString", "HLAunicodeChar", true,
		[] { return std::make_unique<rti1516_2025::HLAunicodeString>(); },
		[](const HLADataElementValue& v)
		{
			FString Str = CoerceString(v);
			return std::make_unique<rti1516_2025::HLAunicodeString>(*Str);
		},
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue { return FString(static_cast<const rti1516_2025::HLAunicodeString&>(e).get().c_str()); });
	add("HLAopaqueData", "HLAbyte", true,
		[] { return std::make_unique<rti1516_2025::HLAopaqueData>(); },
		[](const HLADataElementValue& v)
		{
			TArray<uint8> Bytes = CoerceBytes(v);
			return std::make_unique<rti1516_2025::HLAopaqueData>(reinterpret_cast<const rti1516_2025::Octet*>(Bytes.GetData()), Bytes.Num());
		},
		[](const rti1516_2025::DataElement& e) -> HLADataElementValue
		{
			const auto& Opaque = static_cast<const rti1516_2025::HLAopaqueData&>(e);
			const auto* Bytes = reinterpret_cast<const uint8*>(Opaque.get());
			return TArray<uint8>(Bytes, static_cast<int32>(Opaque.dataLength()));
		});
	//No rti1516_2025::HLAtoken class exists. Leaving lambda functions for createDataElement, createFromValue, and extractValue blank
	add("HLAtoken", "HLAbyte", false, {}, {}, {}, 0);
}

void HLAFomManager::ClearAllFomTypesFromRegistry()
{
	Registry->ClearAllTypes();

	InitializeBasicDataTypes();
	InitializeSimpleDataTypes();
	InitializeEnumDataTypes();
	InitializeArrayDataTypes();
}

bool HLAFomManager::LoadFomXmlIntoRegistry(const FString& FomFullFilePath)
{
	pugi::xml_document doc;

	bool allDataFullyParsed = false;

	if (doc.load_file(*FomFullFilePath, pugi::parse_trim_pcdata))
	{
		pugi::xml_node root = doc.child("objectModel");

		if (!root)
		{
			return allDataFullyParsed;
		}

		allDataFullyParsed = true;

		allDataFullyParsed &= ParseFomObjects(root.select_node("objects/objectClass").node(), TEXT(""));
		allDataFullyParsed &= ParseFomDataTypes(root.child("dataTypes"));
		allDataFullyParsed &= ParseFomInteractions(root.select_node("interactions/interactionClass").node(), TEXT(""));

		//Data types can be represented by types that are defined in different FOMs. After FOM is loaded scan through types to backtrack on still unresolved types.
		ResolvePendingRepresentations();
	}

	return allDataFullyParsed;
}

void HLAFomManager::GenerateFomCode(const TArray<FFilePath>& FomFullFilePaths)
{
	CodeGenerator->GenerateFOMCode(*Registry, FomFullFilePaths);

	//TODO: Check if there is a way we can recompile for the user. 
	// Currently require the user to recompile themselves, but issues can be encountered if they don't have source code in their project (i.e. no sln file).
	// In this case the user would have to remove the binary/intermediate folder in the plugin itself to have UE notice it needs to rebuild.
	// Hot reload won't work as it only supports up to 100 actions and HLA code generation can result in more actions than that.

	//Defer to next tick (game thread). If called from SimBridgeRuntime StartupModule, this verifies that the editor is fully ready
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
		[](float) -> bool
		{
			FMessageDialog::Open(
				EAppMsgType::Ok,
				FText::FromString(TEXT("HLA classes were generated. You'll need to recompile the plugin to use them.")),
				FText::FromString(TEXT("GRILL SimBridge - HLA Code Generation"))
			);
			return false;
		}), 0.0f);
}

bool HLAFomManager::ParseFomObjects(const pugi::xml_node& StartNode, const FString& RunningFullName)
{
	//Perform loose validation to make sure a valid key will be added to the registry
	if (StartNode.empty() || StartNode.child("name").empty())
	{
		return false;
	}

	FString newObjectName = StartNode.child("name").text().get();
	FString updatedFullName = newObjectName;
	if (!RunningFullName.IsEmpty())
	{
		updatedFullName = FString::Printf(TEXT("%s.%s"), *RunningFullName, *newObjectName);
	}

	//If object already exists in the FOM, keep existing info, but continue to update its attribute list
	TSharedPtr<HLAObject> newObject;
	if (TSharedPtr<HLAObject>* existingObject = Registry->Objects.Find(updatedFullName); existingObject && *existingObject)
	{
		UE_LOG(LogFomManager, Log, TEXT("Object with name %s already exists in registry. Appending attributes to its list."), *updatedFullName);
		newObject = *existingObject;
	}
	else
	{
		newObject = MakeShared<HLAObject>(HLAObject
			{
				RunningFullName,
				updatedFullName,
				newObjectName,
				FString(StartNode.child("sharing").text().get()) != "Neither"
			});

		Registry->Objects.Add(updatedFullName, newObject);
	}

	bool allDataFullyParsed = true;

	//Parse attributes
	for (pugi::xml_node attributeNode : StartNode.children("attribute"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		FString newAttributeName = attributeNode.child("name").text().get();
		if (newAttributeName.IsEmpty())
		{
			allDataFullyParsed = false;
			continue;
		}

		//If attribute already exists, skip updating it
		if (newObject->DeclaredAttributes.Contains(newAttributeName))
		{
			UE_LOG(LogFomManager, Log, TEXT("Object %s already has attribute %s. Skipping duplicate..."), *updatedFullName, *newAttributeName);
			continue;
		}

		HLAObjectAttribute newAttribute{
			newAttributeName,
			attributeNode.child("dataType").text().get(),
			FString(attributeNode.child("sharing").text().get()) != "Neither"
		};

		newObject->DeclaredAttributes.Add(newAttributeName, newAttribute);
	}

	//Recurse into children
	for (pugi::xml_node childObjectClass : StartNode.children("objectClass"))
	{
		allDataFullyParsed &= ParseFomObjects(childObjectClass, updatedFullName);
	}

	return allDataFullyParsed;
}

void HLAFomManager::ParseBasicDataPrimitiveAndSemanticTypes(const HLABasicType& BasicDataNode, HLAPrimitiveType& PrimitiveType, HLASemantic& SemanticType)
{
	FString nodeName = BasicDataNode.Name.ToLower();

	if (nodeName.Contains("integer"))
	{
		bool unsignedInt = (nodeName.Contains("unsigned"));

		switch (BasicDataNode.BitSize)
		{
		case 8:
			PrimitiveType = (unsignedInt) ? HLAPrimitiveType::UINT8 : HLAPrimitiveType::INT8;
			break;
		case 16:
			PrimitiveType = (unsignedInt) ? HLAPrimitiveType::UINT16 : HLAPrimitiveType::INT16;
			break;
		case 32:
			PrimitiveType = (unsignedInt) ? HLAPrimitiveType::UINT32 : HLAPrimitiveType::INT32;
			break;
		case 64:
			PrimitiveType = (unsignedInt) ? HLAPrimitiveType::UINT64 : HLAPrimitiveType::INT64;
			break;
		default:
			PrimitiveType = HLAPrimitiveType::UNKNOWN;
			break;
		}

		SemanticType = HLASemantic::NONE;
	}
	else if (nodeName.Contains("float"))
	{
		switch (BasicDataNode.BitSize)
		{
		case 32:
			PrimitiveType = HLAPrimitiveType::FLOAT;
			break;
		case 64:
			PrimitiveType = HLAPrimitiveType::DOUBLE;
			break;
		default:
			PrimitiveType = HLAPrimitiveType::UNKNOWN;
			break;
		}

		SemanticType = HLASemantic::NONE;
	}
	else if (nodeName.Contains("byte"))
	{
		PrimitiveType = HLAPrimitiveType::UINT8;
		SemanticType = HLASemantic::NONE;
	}
	else if (nodeName.Contains("octet"))
	{
		PrimitiveType = HLAPrimitiveType::UINT8;
		SemanticType = HLASemantic::OCTET;
	}
	else if (nodeName.Contains("ascii"))
	{
		PrimitiveType = HLAPrimitiveType::UINT8;
		SemanticType = HLASemantic::CHAR;
	}
	else if (nodeName.Contains("unicode"))
	{
		PrimitiveType = HLAPrimitiveType::UINT16;
		SemanticType = HLASemantic::WCHAR;
	}
	else if (nodeName.Contains("boolean"))
	{
		PrimitiveType = HLAPrimitiveType::INT32;
		SemanticType = HLASemantic::BOOL;
	}
	else
	{
		PrimitiveType = HLAPrimitiveType::UNKNOWN;
		SemanticType = HLASemantic::NONE;
	}
}

bool HLAFomManager::ParseFomDataTypes(const pugi::xml_node& StartNode)
{
	bool allDataFullyParsed = true;

	//basicDataRepresentations
	for (pugi::xml_node basicRecordNode : StartNode.child("basicDataRepresentations").children("basicData"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		FString basicTypeName = basicRecordNode.child("name").text().get();
		if (basicTypeName.IsEmpty())
		{
			allDataFullyParsed = false;
			continue;
		}

		//If the basic type already exists, skip updating it
		if (Registry->BasicTypes.Contains(basicTypeName))
		{
			UE_LOG(LogFomManager, Log, TEXT("Basic record %s already exists in registry. Skipping duplicate..."), *basicTypeName);
			continue;
		}

		HLABasicType newType;
		newType.Name = basicTypeName;
		newType.BitSize = basicRecordNode.child("size").text().as_int();
		newType.BigEndian = FString(basicRecordNode.child("endian").text().get()) == "Big";
		newType.Encoding = basicRecordNode.child("encoding").text().get();
		ParseBasicDataPrimitiveAndSemanticTypes(newType, newType.PrimitiveType, newType.Semantic);

		Registry->BasicTypes.Add(newType.Name, MakeShared<HLABasicType>(newType));
	}

	//simpleDataTypes
	for (pugi::xml_node simpleRecordNode : StartNode.child("simpleDataTypes").children("simpleData"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		FString simpleTypeName = simpleRecordNode.child("name").text().get();
		if (simpleTypeName.IsEmpty())
		{
			allDataFullyParsed = false;
			continue;
		}

		//If the simple type already exists, skip updating it
		if (Registry->SimpleTypes.Contains(simpleTypeName))
		{
			UE_LOG(LogFomManager, Log, TEXT("Simple record %s already exists in registry. Skipping duplicate..."), *simpleTypeName);
			continue;
		}

		HLASimpleType newType;
		newType.Name = simpleTypeName;
		//Representation Basic Type field is not guaranteed to exist in the registry at this point. Store name and resolve after load finished
		newType.RepresentationName = simpleRecordNode.child("representation").text().get();

		Registry->SimpleTypes.Add(newType.Name, MakeShared<HLASimpleType>(newType));
	}

	//enumeratedDataTypes
	for (pugi::xml_node enumRecordNode : StartNode.child("enumeratedDataTypes").children("enumeratedData"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		FString enumTypeName = enumRecordNode.child("name").text().get();
		if (enumTypeName.IsEmpty())
		{
			allDataFullyParsed = false;
			continue;
		}

		//If the enum type already exists, skip updating it
		if (Registry->EnumTypes.Contains(enumTypeName))
		{
			UE_LOG(LogFomManager, Log, TEXT("Enum record %s already exists in registry. Skipping duplicate..."), *enumTypeName);
			continue;
		}

		HLAEnumType newType;
		newType.Name = enumTypeName;
		//Representation Basic Type field is not guaranteed to exist in the registry at this point. Store name and resolve after load finished
		newType.RepresentationName = enumRecordNode.child("representation").text().get();

		//Parse all enum elements
		for (pugi::xml_node enumEntryNode : enumRecordNode.children("enumerator"))
		{
			//Perform loose validation to make sure a valid key will be added to the registry
			if (enumEntryNode.child("value").empty())
			{
				allDataFullyParsed = false;
				continue;
			}

			FString name = enumEntryNode.child("name").text().get();
			int value = enumEntryNode.child("value").text().as_int();

			newType.EnumEntries.Add(value, name);
			newType.EnumNameToValue.Add(name, value);
		}

		Registry->EnumTypes.Add(newType.Name, MakeShared<HLAEnumType>(newType));
	}

	//arrayDataTypes
	for (pugi::xml_node arrayRecordNode : StartNode.child("arrayDataTypes").children("arrayData"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		FString arrayTypeName = arrayRecordNode.child("name").text().get();
		if (arrayTypeName.IsEmpty())
		{
			allDataFullyParsed = false;
			continue;
		}

		//If the array type already exists, skip updating it
		if (Registry->ArrayTypes.Contains(arrayTypeName))
		{
			UE_LOG(LogFomManager, Log, TEXT("Array record %s already exists in registry. Skipping duplicate..."), *arrayTypeName);
			continue;
		}

		HLAArrayType newType;
		newType.Name = arrayTypeName;
		newType.DataType = arrayRecordNode.child("dataType").text().get();
		//Store encoding class. CodeGenerator will still default to HLAfixedArray or HLAvariableArray as the class.
		newType.Encoding = arrayRecordNode.child("encoding").text().get();

		//If cardinality is a positive, whole integer, treat it as a fixed array. Otherwise variable array
		FString cardinalityText = arrayRecordNode.child("cardinality").text().get();
		const FRegexPattern Pattern(TEXT("^[0-9]+$"));
		FRegexMatcher Matcher(Pattern, cardinalityText);
		newType.IsVariableArray = !Matcher.FindNext();
		
		if (!newType.IsVariableArray)
		{
			LexTryParseString(newType.FixedArrayCardinality, *cardinalityText);
		}

		Registry->ArrayTypes.Add(newType.Name, MakeShared<HLAArrayType>(newType));
	}

	//fixedRecordDataTypes
	for (pugi::xml_node fixedRecordNode : StartNode.child("fixedRecordDataTypes").children("fixedRecordData"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		FString fixedTypeName = fixedRecordNode.child("name").text().get();
		if (fixedTypeName.IsEmpty())
		{
			allDataFullyParsed = false;
			continue;
		}

		//If the fixed type already exists, skip updating it
		if (Registry->FixedTypes.Contains(fixedTypeName))
		{
			UE_LOG(LogFomManager, Log, TEXT("Fixed record %s already exists in registry. Skipping duplicate..."), *fixedTypeName);
			continue;
		}

		HLAFixedType newType;
		newType.Name = fixedTypeName;
		//Store encoding class. CodeGenerator will still default to HLAfixedRecord as the class.
		newType.Encoding = fixedRecordNode.child("encoding").text().get();

		//Parse all fields
		for (pugi::xml_node fieldNode : fixedRecordNode.children("field"))
		{
			HLAFixedField newField{
				fieldNode.child("name").text().get(),
				fieldNode.child("dataType").text().get()
			};

			newType.Fields.Add(newField);
		}

		Registry->FixedTypes.Add(newType.Name, MakeShared<HLAFixedType>(newType));
	}

	//variantRecordDataTypes
	for (pugi::xml_node variantRecordNode : StartNode.child("variantRecordDataTypes").children("variantRecordData"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		FString variantTypeName = variantRecordNode.child("name").text().get();
		if (variantTypeName.IsEmpty())
		{
			allDataFullyParsed = false;
			continue;
		}

		//If the variant type already exists, skip updating it
		if (Registry->VariantTypes.Contains(variantTypeName))
		{
			UE_LOG(LogFomManager, Log, TEXT("Variant record %s already exists in registry. Skipping duplicate..."), *variantTypeName);
			continue;
		}

		HLAVariantType newType;
		newType.Name = variantTypeName;
		newType.DiscriminantName = variantRecordNode.child("discriminant").text().get();
		newType.DiscriminantDataType = variantRecordNode.child("dataType").text().get();
		//Store encoding class. CodeGenerator will still default to HLAvariantRecord or HLAextendableVariantRecord as the class.
		newType.Encoding = variantRecordNode.child("encoding").text().get();
		newType.IsExtendable = newType.Encoding.Contains("extendable");

		//Parse all alternatives
		for (pugi::xml_node alternativeNode : variantRecordNode.children("alternative"))
		{
			//Perform loose validation to make sure a valid key will be added to the registry
			FString enumerator = alternativeNode.child("enumerator").text().get();
			if (enumerator.IsEmpty())
			{
				allDataFullyParsed = false;
				continue;
			}

			TArray<FString> allEnumsForAlternative;
			enumerator.ParseIntoArray(allEnumsForAlternative, TEXT(","), true);

			HLAVariantAlternative newAlternative{
				alternativeNode.child("name").text().get(),
				allEnumsForAlternative,
				alternativeNode.child("dataType").text().get()
			};

			newType.Alternatives.Add(newAlternative);

			for (FString enumEntry : allEnumsForAlternative)
			{
				newType.EnumToAlternatives.Add(enumEntry.TrimStartAndEnd(), newAlternative);
			}
		}

		Registry->VariantTypes.Add(newType.Name, MakeShared<HLAVariantType>(newType));
	}

	return allDataFullyParsed;
}

bool HLAFomManager::ParseFomInteractions(const pugi::xml_node& StartNode, const FString& RunningFullName)
{
	//Perform loose validation to make sure a valid key will be added to the registry
	if (StartNode.empty() || StartNode.child("name").empty())
	{
		return false;
	}

	FString newInteractionName = StartNode.child("name").text().get();
	FString updatedFullName = newInteractionName;
	if (!RunningFullName.IsEmpty())
	{
		updatedFullName = FString::Printf(TEXT("%s.%s"), *RunningFullName, *newInteractionName);
	}

	//If interaction already exists in the FOM, keep existing info, but continue to update its parameter list
	TSharedPtr<HLAInteraction> newInteraction;
	if (TSharedPtr<HLAInteraction>* existingInteraction = Registry->Interactions.Find(updatedFullName); existingInteraction && *existingInteraction)
	{
		UE_LOG(LogFomManager, Log, TEXT("Interaction with name %s already exists in registry. Appending parameters to its list."), *updatedFullName);
		newInteraction = *existingInteraction;
	}
	else
	{
		newInteraction = MakeShared<HLAInteraction>(HLAInteraction{
		   RunningFullName,
		   updatedFullName,
		   newInteractionName,
		   FString(StartNode.child("sharing").text().get()) != "Neither"
			});

		Registry->Interactions.Add(updatedFullName, newInteraction);
	}

	bool allDataFullyParsed = true;

	//Parse parameters
	for (pugi::xml_node parameterNode : StartNode.children("parameter"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		FString newParameterName = parameterNode.child("name").text().get();
		if (newParameterName.IsEmpty())
		{
			allDataFullyParsed = false;
			continue;
		}

		//If parameter already exists, skip updating it
		if (newInteraction->DeclaredParameters.Contains(newParameterName))
		{
			UE_LOG(LogFomManager, Log, TEXT("Interaction %s already has parameter %s. Skipping duplicate..."), *updatedFullName, *newParameterName);
			continue;
		}

		HLAInteractionParameter newParameter{
			newParameterName,
			parameterNode.child("dataType").text().get()
		};

		newInteraction->DeclaredParameters.Add(newParameter.Name, newParameter);
	}

	//Recurse into children
	for (pugi::xml_node childObjectClass : StartNode.children("interactionClass"))
	{
		allDataFullyParsed &= ParseFomInteractions(childObjectClass, updatedFullName);
	}

	return allDataFullyParsed;
}

void HLAFomManager::ResolvePendingRepresentations()
{
	auto Resolve = [this](auto& Types)
		{
			for (auto& Pair : Types)
			{
				auto& Type = *Pair.Value;
				//Only resolve if it has not already been set
				if (!Type.Representation.Name.IsEmpty())
				{
					continue;
				}
				if (const TSharedPtr<HLABasicType> Basic = Registry->BasicTypes.FindRef(Type.RepresentationName))
				{
					Type.Representation = *Basic;
				}
			}
		};

	Resolve(Registry->SimpleTypes);
	Resolve(Registry->EnumTypes);
}
