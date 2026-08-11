// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFomManager.h"

DEFINE_LOG_CATEGORY(LogFomManager);

HLAFomManager::HLAFomManager()
{
	Registry = std::make_unique<HLATypeRegistry>();
	CodeGenerator = std::make_unique<HLACodeGenerator>();
}

void HLAFomManager::InitializeBasicDataTypes()
{
	auto add = [&](FString name, HLAPrimitiveType primitiveType, HLASemantic semantic, int bitSize, bool bigEndian)
		{
			HLABasicType newType;
			newType.Name = name;
			newType.BitSize = bitSize;
			newType.BigEndian = bigEndian;
			newType.PrimitiveType = primitiveType;
			newType.Semantic = semantic;
			newType.IsFomType = false;

			Registry->BasicTypes.Add(name, newType);
		};

	add("HLAfloat32BE", HLAPrimitiveType::FLOAT, HLASemantic::NONE, 32, true);
	add("HLAfloat32LE", HLAPrimitiveType::FLOAT, HLASemantic::NONE, 32, false);
	add("HLAfloat64BE", HLAPrimitiveType::DOUBLE, HLASemantic::NONE, 64, true);
	add("HLAfloat64LE", HLAPrimitiveType::DOUBLE, HLASemantic::NONE, 64, false);

	add("HLAinteger16BE", HLAPrimitiveType::INT16, HLASemantic::NONE, 16, true);
	add("HLAinteger16LE", HLAPrimitiveType::INT16, HLASemantic::NONE, 16, false);
	add("HLAinteger32BE", HLAPrimitiveType::INT32, HLASemantic::NONE, 32, true);
	add("HLAinteger32LE", HLAPrimitiveType::INT32, HLASemantic::NONE, 32, false);
	add("HLAinteger64BE", HLAPrimitiveType::INT64, HLASemantic::NONE, 64, true);
	add("HLAinteger64LE", HLAPrimitiveType::INT64, HLASemantic::NONE, 64, false);

	add("HLAunsignedInteger8", HLAPrimitiveType::UINT8, HLASemantic::NONE, 8, false);
	add("HLAunsignedInteger16BE", HLAPrimitiveType::UINT16, HLASemantic::NONE, 16, true);
	add("HLAunsignedInteger16LE", HLAPrimitiveType::UINT16, HLASemantic::NONE, 16, false);
	add("HLAunsignedInteger32BE", HLAPrimitiveType::UINT32, HLASemantic::NONE, 32, true);
	add("HLAunsignedInteger32LE", HLAPrimitiveType::UINT32, HLASemantic::NONE, 32, false);
	add("HLAunsignedInteger64BE", HLAPrimitiveType::UINT64, HLASemantic::NONE, 64, true);
	add("HLAunsignedInteger64LE", HLAPrimitiveType::UINT64, HLASemantic::NONE, 64, false);

	add("HLAoctet", HLAPrimitiveType::UINT8, HLASemantic::OCTET, 8, true);
	add("HLAoctetPairBE", HLAPrimitiveType::UINT16, HLASemantic::OCTET, 16, true);
	add("HLAoctetPairLE", HLAPrimitiveType::UINT16, HLASemantic::OCTET, 16, false);
}

void HLAFomManager::InitializeSimpleDataTypes()
{
	auto add = [&](FString name, FString representation)
		{
			HLASimpleType newType;
			newType.Name = name;

			if (const auto& basicData = Registry->BasicTypes.Find(representation); basicData)
			{
				newType.Representation = *basicData;
			}

			Registry->SimpleTypes.Add(name, newType);
		};

	add("HLAbyte", "HLAoctet");
	add("HLAASCIIchar", "HLAoctet");
	add("HLAunicodeChar", "HLAoctetPairBE");
	add("HLAinteger64Time", "HLAinteger64BE");
	add("HLAfloat64Time", "HLAfloat64BE");
}

void HLAFomManager::InitializeEnumDataTypes()
{
	auto add = [&](FString name, FString representation, TMap<int, FString> enumEntries)
		{
			HLAEnumType newType;
			newType.Name = name;

			if (const auto& basicData = Registry->BasicTypes.Find(representation); basicData)
			{
				newType.Representation = *basicData;
			}

			newType.EnumEntries = enumEntries;

			Registry->EnumTypes.Add(name, newType);
		};

	add("HLAboolean", "HLAinteger32BE", TMap<int, FString>{{0, "HLAfalse"}, { 1, "HLAtrue" }});
}

void HLAFomManager::InitializeArrayDataTypes()
{
	auto add = [&](FString name, FString dataType, bool isVariableArray, uint32_t arrayCardinality = 0)
		{
			HLAArrayType newType;
			newType.Name = name;
			newType.DataType = dataType;
			newType.IsVariableArray = isVariableArray;
			newType.FixedArrayCardinality = arrayCardinality;

			Registry->ArrayTypes.Add(name, newType);
		};

	add("HLAASCIIstring", "HLAASCIIchar", true);
	add("HLAunicodeString", "HLAunicodeChar", true);
	add("HLAopaqueData", "HLAbyte", true);
	add("HLAtoken", "HLAbyte", false);
}

bool HLAFomManager::ClearAndLoadNewFomXmlIntoRegistry(const FString& FomFullFilePath)
{
	Registry->ClearAllTypes();

	InitializeBasicDataTypes();
	InitializeSimpleDataTypes();
	InitializeEnumDataTypes();
	InitializeArrayDataTypes();

	return LoadFomXmlIntoRegistry(FomFullFilePath);
}

bool HLAFomManager::LoadFomXmlIntoRegistry(const FString& FomFullFilePath)
{
	pugi::xml_document doc;

	bool allDataFullyParsed = false;

	if (doc.load_file(*FomFullFilePath))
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

	}

	return allDataFullyParsed;
}

void HLAFomManager::GenerateFomCode(const FString& FomFullFilePath)
{
	CodeGenerator->GenerateFOMCode(*Registry, FomFullFilePath);

	//TODO: Check if there is a way we can recompile for the user. 
	// Currently require the user to recompile themselves, but issues can be encountered if they don't have source code in their project (i.e. no sln file).
	// In this case the user would have to remove the binary/intermediate folder in the plugin itself to have UE notice it needs to rebuild.
	// Hot reload won't work as it only supports up to 100 actions and HLA code generation can result in more actions than that.

	//Defer to next tick (game thread). If called from DISRuntime StartupModule, this verifies that the editor is fully ready
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
		[](float) -> bool
		{
			FMessageDialog::Open(
				EAppMsgType::Ok,
				FText::FromString(TEXT("HLA classes were generated. You'll need to recompile the plugin to use them.")),
				FText::FromString(TEXT("GRILL DIS - HLA Code Generation"))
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

	HLAObject newObject{
		updatedFullName,
		newObjectName,
		FString(StartNode.child("sharing").text().get()) != "Neither"
	};

	bool allDataFullyParsed = true;

	//Parse attributes
	for (pugi::xml_node attributeNode : StartNode.children("attribute"))
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		if (attributeNode.child("name").empty())
		{
			allDataFullyParsed = false;
			continue;
		}

		HLAObjectAttribute newAttribute{
			attributeNode.child("name").text().get(),
			attributeNode.child("dataType").text().get(),
			FString(attributeNode.child("sharing").text().get()) != "Neither"
		};

		newObject.Attributes.Add(newAttribute.Name, newAttribute);
	}

	Registry->Objects.Add(updatedFullName, newObject);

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
		SemanticType = HLASemantic::NONE;
	}
	else if (nodeName.Contains("unicode"))
	{
		PrimitiveType = HLAPrimitiveType::UINT16;
		SemanticType = HLASemantic::NONE;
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
	for (pugi::xml_node basicRecordNode : StartNode.child("basicDataRepresentations").children())
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		if (basicRecordNode.child("name").empty())
		{
			allDataFullyParsed = false;
			continue;
		}

		HLABasicType newType;
		newType.Name = basicRecordNode.child("name").text().get();
		newType.BitSize = basicRecordNode.child("size").text().as_int();
		newType.BigEndian = FString(basicRecordNode.child("endian").text().get()) == "Big";
		ParseBasicDataPrimitiveAndSemanticTypes(newType, newType.PrimitiveType, newType.Semantic);
		newType.IsFomType = true;

		Registry->BasicTypes.Add(newType.Name, newType);
	}

	//simpleDataTypes
	for (pugi::xml_node simpleRecordNode : StartNode.child("simpleDataTypes").children())
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		if (simpleRecordNode.child("name").empty())
		{
			allDataFullyParsed = false;
			continue;
		}

		HLASimpleType newType;
		newType.Name = simpleRecordNode.child("name").text().get();

		FString representation = simpleRecordNode.child("representation").text().get();

		if (const auto& basicData = Registry->BasicTypes.Find(representation); basicData)
		{
			newType.Representation = *basicData;
		}
		else
		{
			UE_LOG(LogFomManager, Error, TEXT("Could not find Basic Type %s for Simple Record %s in given FOM XML."), *representation, *newType.Name);
		}

		Registry->SimpleTypes.Add(newType.Name, newType);
	}

	//enumeratedDataTypes
	for (pugi::xml_node enumRecordNode : StartNode.child("enumeratedDataTypes").children())
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		if (enumRecordNode.child("name").empty())
		{
			allDataFullyParsed = false;
			continue;
		}

		HLAEnumType newType;
		newType.Name = enumRecordNode.child("name").text().get();

		FString representation = enumRecordNode.child("representation").text().get();

		if (const auto& basicData = Registry->BasicTypes.Find(representation); basicData)
		{
			newType.Representation = *basicData;
		}
		else
		{
			UE_LOG(LogFomManager, Error, TEXT("Could not find Basic Type %s for Enum Record %s in given FOM XML."), *representation, *newType.Name);
		}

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
		}

		Registry->EnumTypes.Add(newType.Name, newType);
	}

	//arrayDataTypes
	for (pugi::xml_node arrayRecordNode : StartNode.child("arrayDataTypes").children())
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		if (arrayRecordNode.child("name").empty())
		{
			allDataFullyParsed = false;
			continue;
		}

		HLAArrayType newType;
		newType.Name = arrayRecordNode.child("name").text().get();
		newType.DataType = arrayRecordNode.child("dataType").text().get();
		newType.IsVariableArray = FString(arrayRecordNode.child("encoding").text().get()).Contains("variable");

		if (!newType.IsVariableArray)
		{
			newType.FixedArrayCardinality = static_cast<uint32_t>(arrayRecordNode.child("cardinality").text().as_uint());
		}

		Registry->ArrayTypes.Add(newType.Name, newType);
	}

	//fixedRecordDataTypes
	for (pugi::xml_node fixedRecordNode : StartNode.child("fixedRecordDataTypes").children())
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		if (fixedRecordNode.child("name").empty())
		{
			allDataFullyParsed = false;
			continue;
		}

		HLAFixedType newType;
		newType.Name = fixedRecordNode.child("name").text().get();

		//Parse all fields
		for (pugi::xml_node fieldNode : fixedRecordNode.children("field"))
		{
			HLAFixedField newField{
				fieldNode.child("name").text().get(),
				fieldNode.child("dataType").text().get()
			};

			newType.Fields.push_back(newField);
		}

		Registry->FixedTypes.Add(newType.Name, newType);
	}

	//variantRecordDataTypes
	for (pugi::xml_node variantRecordNode : StartNode.child("variantRecordDataTypes").children())
	{
		//Perform loose validation to make sure a valid key will be added to the registry
		if (variantRecordNode.child("name").empty())
		{
			allDataFullyParsed = false;
			continue;
		}

		HLAVariantType newType;
		newType.Name = variantRecordNode.child("name").text().get();
		newType.DiscriminantName = variantRecordNode.child("discriminant").text().get();
		newType.DiscriminantDataType = variantRecordNode.child("dataType").text().get();

		//Parse all alternatives
		for (pugi::xml_node alternativeNode : variantRecordNode.children("alternative"))
		{
			//Perform loose validation to make sure a valid key will be added to the registry
			if (alternativeNode.child("enumerator").empty())
			{
				allDataFullyParsed = false;
				continue;
			}

			FString enumerator = alternativeNode.child("enumerator").text().get();
			TArray<FString> allEnumsForAlternative;
			enumerator.ParseIntoArray(allEnumsForAlternative, TEXT(", "), true);

			HLAVariantAlternative newAlternative{
				alternativeNode.child("name").text().get(),
				allEnumsForAlternative,
				alternativeNode.child("dataType").text().get()
			};

			newType.Alternatives.Add(newAlternative);

			for (FString enumEntry : allEnumsForAlternative)
			{
				newType.EnumToAlternatives.Add(enumEntry, newAlternative);
			}
		}

		Registry->VariantTypes.Add(newType.Name, newType);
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

	HLAInteraction newInteraction{
		updatedFullName,
		newInteractionName,
		FString(StartNode.child("sharing").text().get()) != "Neither"
	};

	//Parse attributes
	for (pugi::xml_node parameterNode : StartNode.children("parameter"))
	{
		HLAInteractionParameter newParameter{
			parameterNode.child("name").text().get(),
			parameterNode.child("dataType").text().get()
		};

		newInteraction.Parameters.Add(newParameter.Name, newParameter);
	}

	Registry->Interactions.Add(updatedFullName, newInteraction);

	bool allDataFullyParsed = true;

	//Recurse into children
	for (pugi::xml_node childObjectClass : StartNode.children("interactionClass"))
	{
		allDataFullyParsed &= ParseFomInteractions(childObjectClass, updatedFullName);
	}

	return allDataFullyParsed;
}
