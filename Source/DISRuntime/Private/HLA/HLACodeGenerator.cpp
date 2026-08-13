// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLACodeGenerator.h"
#include "HLA/HLATypeRegistry.h"
#include "HLA/HLATypeDecoder.h"
#include "DISPluginSettings.h"
#include "Interfaces/IPluginManager.h"
#include <string>

DEFINE_LOG_CATEGORY(LogHLACodeGen);

const TSet<FString> HLACodeGenerator::ReservedKeywords =
{
	//C++ keywords
	TEXT("alignas"),TEXT("alignof"),TEXT("and"),TEXT("and_eq"),TEXT("asm"),
	TEXT("auto"),TEXT("bitand"),TEXT("bitor"),TEXT("bool"),TEXT("break"),
	TEXT("case"),TEXT("catch"),TEXT("char"),TEXT("char8_t"),TEXT("char16_t"),
	TEXT("char32_t"),TEXT("class"),TEXT("compl"),TEXT("concept"),TEXT("const"),
	TEXT("consteval"),TEXT("constexpr"),TEXT("constinit"),TEXT("const_cast"),
	TEXT("continue"),TEXT("co_await"),TEXT("co_return"),TEXT("co_yield"),
	TEXT("decltype"),TEXT("default"),TEXT("delete"),TEXT("do"),TEXT("double"),
	TEXT("dynamic_cast"),TEXT("else"),TEXT("enum"),TEXT("explicit"),TEXT("export"),
	TEXT("extern"),TEXT("false"),TEXT("float"),TEXT("for"),TEXT("friend"),
	TEXT("goto"),TEXT("if"),TEXT("inline"),TEXT("int"),TEXT("long"),TEXT("mutable"),
	TEXT("namespace"),TEXT("new"),TEXT("noexcept"),TEXT("not"),TEXT("not_eq"),
	TEXT("nullptr"),TEXT("operator"),TEXT("or"),TEXT("or_eq"),TEXT("private"),
	TEXT("protected"),TEXT("public"),TEXT("register"),TEXT("reinterpret_cast"),
	TEXT("requires"),TEXT("return"),TEXT("short"),TEXT("signed"),TEXT("sizeof"),
	TEXT("static"),TEXT("static_assert"),TEXT("static_cast"),TEXT("struct"),
	TEXT("switch"),TEXT("template"),TEXT("this"),TEXT("thread_local"),TEXT("throw"),
	TEXT("true"),TEXT("try"),TEXT("typedef"),TEXT("typeid"),TEXT("typename"),
	TEXT("union"),TEXT("unsigned"),TEXT("using"),TEXT("virtual"),TEXT("void"),
	TEXT("volatile"),TEXT("wchar_t"),TEXT("while"),TEXT("xor"),TEXT("xor_eq"),
	//Unreal names to avoid
	TEXT("None"),TEXT("Object"),TEXT("Actor"),TEXT("Component"),TEXT("Name"),
	TEXT("Text"),TEXT("String"),TEXT("Array"),TEXT("Map"),TEXT("Set"),
	TEXT("Type"),TEXT("Class"),TEXT("Super"),TEXT("Self"),TEXT("World"),TEXT("Owner")
};

HLACodeGenerator::HLACodeGenerator()
{
}

HLACodeGenerator::~HLACodeGenerator()
{
}

FString HLACodeGenerator::CreateDefaultOutputDirectory() const
{
	//Get the location of the GRILL DIS Plugin folder
	TSharedPtr<IPlugin> GrillDIS = IPluginManager::Get().FindPlugin("GRILLDISForUnreal");
	FString OutputDir;

	if (GrillDIS)
	{
		OutputDir = FPaths::ConvertRelativePathToFull(GrillDIS->GetBaseDir().Append("\\Source\\DISRuntime\\Generated"));

		// Ensure output directory exists before writing anything
		IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
		if (!PlatformFile.DirectoryExists(*OutputDir))
		{
			PlatformFile.CreateDirectoryTree(*OutputDir);
		}
		else
		{
			CleanseGeneratedFiles(OutputDir);
		}
	}

	return OutputDir;
}

void HLACodeGenerator::CleanseGeneratedFiles(FString OutputDir) const
{
	// Only delete files we generated based on their name and extensions
	static const TArray<FString> ManagedPrefixes =
	{
		TEXT("HLAGen_"),
		TEXT("HLAGenObj_"),
		TEXT("HLAGenInt_")
	};

	static const TArray<FString> ManagedExtensions =
	{
		TEXT(".h"),
		TEXT(".cpp"),
		TEXT(".meta"),
	};

	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	TArray<FString> FilesToDelete;

	//Iterate the directory and find the generated files
	PlatformFile.IterateDirectory(*OutputDir,
		[&](const TCHAR* FilenameOrDirectory, bool bIsDirectory) -> bool
		{
			//Skip subdirectories
			if (bIsDirectory)
			{
				return true;
			}

			FString Filename = FPaths::GetCleanFilename(FilenameOrDirectory);
			FString Extension = FPaths::GetExtension(Filename, true);

			//Must match both a managed prefix and a managed extension
			bool bManagedExtension = ManagedExtensions.Contains(Extension);
			bool bManagedPrefix = ManagedPrefixes.ContainsByPredicate(
				[&](const FString& Prefix)
				{
					return Filename.StartsWith(Prefix);
				});

			if (bManagedExtension && bManagedPrefix)
			{
				FilesToDelete.Add(FilenameOrDirectory);
			}

			return true;
		});

	//Remove the found files
	for (const FString& FilePath : FilesToDelete)
	{
		PlatformFile.DeleteFile(*FilePath);
	}
}

FString HLACodeGenerator::HLABasicTypeToCppType(const HLABasicType& BasicType) const
{
	switch (BasicType.Semantic)
	{
	case HLASemantic::BOOL:
		return "bool";
	case HLASemantic::CHAR:
		return "FString";
	case HLASemantic::WCHAR:
		return "FString";
	default:
		switch (BasicType.PrimitiveType)
		{
		case HLAPrimitiveType::FLOAT:
			return "float";
		case HLAPrimitiveType::DOUBLE:
			return "double";
		case HLAPrimitiveType::INT8:
		case HLAPrimitiveType::INT16:
		case HLAPrimitiveType::INT32:
			return "int32";
		case HLAPrimitiveType::INT64:
			return "int64";
		case HLAPrimitiveType::UINT8:
			return "uint8";
		case HLAPrimitiveType::UINT16:
		case HLAPrimitiveType::UINT32:
			return "int32";
		case HLAPrimitiveType::UINT64:
			return "int64";
		default:
			return "double";
		}
	}
}

FString HLACodeGenerator::HLABasicTypeToAccessor(const HLABasicType& BasicType) const
{
	switch (BasicType.Semantic)
	{
	case HLASemantic::BOOL:
		return "->AsBool()";
	case HLASemantic::CHAR:
		return "->AsString()";
	case HLASemantic::WCHAR:
		return "->AsString()";
	default:
		switch (BasicType.PrimitiveType)
		{
		case HLAPrimitiveType::FLOAT:
			return "->AsFloat()";
		case HLAPrimitiveType::DOUBLE:
			return "->AsDouble()";
		case HLAPrimitiveType::INT8:
		case HLAPrimitiveType::INT16:
		case HLAPrimitiveType::INT32:
			return "->AsInt32()";
		case HLAPrimitiveType::INT64:
			return "->AsInt64()";
		case HLAPrimitiveType::UINT8:
			return "->AsUInt8()";
		case HLAPrimitiveType::UINT16:
			return "->AsInt32()";
		case HLAPrimitiveType::UINT32:
			return "->AsInt32()";
		case HLAPrimitiveType::UINT64:
			return "->AsInt64()";
		default:
			return "->AsDouble()";
		}
	}
}

FString HLACodeGenerator::ResolveAccessor(const HLABaseType& BaseType) const
{
	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
		return FString::Printf(TEXT("%s"), *HLABasicTypeToAccessor(static_cast<const HLABasicType&>(BaseType)));
	case HLATypeKind::SIMPLE:
		return FString::Printf(TEXT("%s"), *HLABasicTypeToAccessor(static_cast<const HLASimpleType&>(BaseType).Representation));
	case HLATypeKind::ENUM:
		return TEXT("->AsEnumValue()");
	default:
		return FString();
	}
}

//Resolves a FOM type name to a C++ declaration string
FString HLACodeGenerator::ResolveToCppDeclaration(const HLATypeRegistry& Registry, const HLABaseType& BaseType, bool IfArrayAppendTArray) const
{
	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
		return HLABasicTypeToCppType(static_cast<const HLABasicType&>(BaseType));
	case HLATypeKind::SIMPLE:
		return HLABasicTypeToCppType(static_cast<const HLASimpleType&>(BaseType).Representation);
	case HLATypeKind::ENUM:
	{
		HLAEnumType enumType = static_cast<const HLAEnumType&>(BaseType);

		//Enum representations over uint8 are not supported within Unreal Engine blueprints. Just represent as int32 in this case
		return (enumType.Representation.BitSize > 8) ? TEXT("int32") : FString::Printf(TEXT("EHLA_%s"), *SanitizePascal(BaseType.Name));
	}
	case HLATypeKind::ARRAY:
	{
		FString elemType;
		FString arrayDataType = static_cast<const HLAArrayType&>(BaseType).DataType;

		try
		{
			const HLABaseType& arrayDataBaseType = Registry.FindDataType(arrayDataType);
			if (arrayDataBaseType.GetKind() == HLATypeKind::ARRAY)
			{
				return FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(BaseType.Name));
			}
			else
			{
				elemType = *ResolveToCppDeclaration(Registry, arrayDataBaseType);
			}
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayDataType, *BaseType.Name);
		}

		return (IfArrayAppendTArray) ? FString::Printf(TEXT("TArray<%s>"), *elemType) : elemType;
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		return FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(BaseType.Name));
	default:
		//Unknown type - fall back to dynamic value, log warning
		UE_LOG(LogHLACodeGen, Warning, TEXT("Unknown type '%s', falling back to UHLAValue*"), *FString(BaseType.Name));
		return TEXT("UHLAValue*");
	}
}

FString HLACodeGenerator::ResolveArrayToOverloadAssignment(const HLATypeRegistry& Registry, const HLABaseType& ArrayDataType, const FString& VariableCppType, const FString& VariableName, const bool& IsStructField) const
{
	FString operatorOverload;

	FString accessor = ResolveAccessor(ArrayDataType);
	operatorOverload += FString::Printf(TEXT("        %s.Empty();\n"), *VariableName);
	operatorOverload += (IsStructField)
		? FString::Printf(TEXT("        for (auto& arrayEntry : (*InValue->StructFields.Find(\"%s\"))->ArrayElements)\n"), *VariableName)
		: FString::Printf(TEXT("        for (auto& arrayEntry : InValue->ArrayElements)\n"));

	if (accessor.IsEmpty())
	{
		operatorOverload += TEXT("        {\n");
		operatorOverload += FString::Printf(TEXT("            %s& itemToAdd = %s.AddDefaulted_GetRef();\n"), *VariableCppType, *VariableName);
		operatorOverload += TEXT("            itemToAdd = arrayEntry;\n")
			TEXT("        }\n");
	}
	else
	{
		operatorOverload += (ArrayDataType.GetKind() == HLATypeKind::ENUM)
			? FString::Printf(TEXT("            %s.Add(static_cast<%s>(arrayEntry%s));\n\n"), *VariableName, *VariableCppType, *accessor)
			: FString::Printf(TEXT("            %s.Add(arrayEntry%s);\n\n"), *VariableName, *accessor);
	}

	return operatorOverload;
}

FString HLACodeGenerator::ResolveStructFieldToOverloadAssignment(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableCppType, const FString& VariableName) const
{
	FString operatorOverload;

	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
		operatorOverload += FString::Printf(TEXT("        %s = (*InValue->StructFields.Find(\"%s\"))%s;\n"),
			*VariableName, *VariableName, *HLABasicTypeToAccessor(static_cast<const HLABasicType&>(BaseType)));
		break;
	case HLATypeKind::SIMPLE:
		operatorOverload += FString::Printf(TEXT("        %s = (*InValue->StructFields.Find(\"%s\"))%s;\n"),
			*VariableName, *VariableName, *HLABasicTypeToAccessor(static_cast<const HLASimpleType&>(BaseType).Representation));
		break;
	case HLATypeKind::ENUM:
	{
		HLAEnumType enumType = static_cast<const HLAEnumType&>(BaseType);

		//Enum representations over uint8 are not supported within Unreal Engine blueprints. Just represent as int32 in this case
		operatorOverload += (enumType.Representation.BitSize > 8) ?
			FString::Printf(TEXT("        %s = (*InValue->StructFields.Find(\"%s\"))->AsEnumValue();\n"), *VariableName, *VariableName) :
			FString::Printf(TEXT("        %s = static_cast<%s>((*InValue->StructFields.Find(\"%s\"))->AsEnumValue());\n"),
				*VariableName, *VariableCppType, *VariableName);
		break;
	}
	case HLATypeKind::ARRAY:
	{
		const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(BaseType);

		try
		{
			const HLABaseType& arrayBaseType = Registry.FindDataType(arrayType.DataType);
			if (arrayBaseType.GetKind() == HLATypeKind::ARRAY)
			{
				operatorOverload += FString::Printf(TEXT("        %s = *InValue->StructFields.Find(\"%s\");\n"), *VariableName, *VariableName);
			}
			else
			{
				FString arrayBaseCppType = ResolveToCppDeclaration(Registry, arrayBaseType, false);
				operatorOverload += ResolveArrayToOverloadAssignment(Registry, arrayBaseType, arrayBaseCppType, VariableName, true);
			}
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayType.DataType, *BaseType.Name);
		}
		break;
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		operatorOverload += FString::Printf(TEXT("        %s = *InValue->StructFields.Find(\"%s\");\n"), *VariableName, *VariableName);
		break;
	}

	return operatorOverload;
}

FString HLACodeGenerator::ResolveArrayToHlaValue(const HLATypeRegistry& Registry, const HLABaseType& ArrayDataType, const FString& VariableName, const bool& IsStructField) const
{
	FString hlaValue;
	FString arrayName = TEXT("result");

	if (IsStructField)
	{
		arrayName = FString::Printf(TEXT("%s_ArrayValue"), *VariableName);
		hlaValue += FString::Printf(TEXT("        UHLAValue* %s = NewObject<UHLAValue>();\n"), *arrayName);
	}

	hlaValue += FString::Printf(TEXT("        for (auto& arrayEntry : %s)\n"), *VariableName);
	hlaValue += TEXT("        {\n");

	auto AppendArrayElement = [&](const bool& IsEnum = false)
		{
			hlaValue += TEXT("            UHLAValue* arrayValueEntry = NewObject<UHLAValue>();\n");
			hlaValue += (IsEnum)
				? TEXT("            arrayValueEntry->NumericValue = static_cast<double>(arrayEntry);\n")
				: TEXT("            arrayValueEntry->NumericValue = arrayEntry;\n");
			hlaValue += FString::Printf(TEXT("            %s->ArrayElements.Add(arrayValueEntry);\n"), *arrayName);
		};

	switch (ArrayDataType.GetKind())
	{
	case HLATypeKind::BASIC:
	case HLATypeKind::SIMPLE:
		AppendArrayElement();
		break;
	case HLATypeKind::ENUM:
		AppendArrayElement(true);
		break;
	case HLATypeKind::ARRAY:
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		hlaValue += FString::Printf(TEXT("            %s->ArrayElements.Add(arrayEntry.ToHLAValue());\n"), *arrayName);

		break;
	}

	hlaValue += TEXT("        }\n");

	if (IsStructField)
	{
		hlaValue += FString::Printf(TEXT("        result->StructFields.Add(TEXT(\"%s\"), %s);\n"), *VariableName, *arrayName);
	}

	return hlaValue;
}

FString HLACodeGenerator::ResolveStructFieldToHlaValue(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableName) const
{
	FString hlaValue;

	auto AppendBasicElement = [&](const bool& IsEnum = false)
		{
			FString newValueEntryName = FString::Printf(TEXT("%s_Value"), *VariableName);
			hlaValue += FString::Printf(TEXT("        UHLAValue* %s = NewObject<UHLAValue>();\n"), *newValueEntryName);
			hlaValue += (IsEnum)
				? FString::Printf(TEXT("        %s->NumericValue = static_cast<double>(%s);\n"), *newValueEntryName, *VariableName)
				: FString::Printf(TEXT("        %s->NumericValue = %s;\n"), *newValueEntryName, *VariableName);
			hlaValue += FString::Printf(TEXT("        result->StructFields.Add(TEXT(\"%s\"), %s);\n"), *VariableName, *newValueEntryName);
		};

	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
	case HLATypeKind::SIMPLE:
		AppendBasicElement();
		break;
	case HLATypeKind::ENUM:
		AppendBasicElement(true);
		break;
	case HLATypeKind::ARRAY:
	{
		const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(BaseType);

		try
		{
			const HLABaseType& arrayBaseType = Registry.FindDataType(arrayType.DataType);
			if (arrayBaseType.GetKind() == HLATypeKind::ARRAY)
			{
				hlaValue += FString::Printf(TEXT("        result->StructFields.Add(TEXT(\"%s\"), %s.ToHLAValue());\n"), *VariableName, *VariableName);
			}
			else
			{
				hlaValue += ResolveArrayToHlaValue(Registry, arrayBaseType, VariableName, true);
			}
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayType.DataType, *BaseType.Name);
		}
		break;
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		hlaValue += FString::Printf(TEXT("        result->StructFields.Add(TEXT(\"%s\"), %s.ToHLAValue());\n"), *VariableName, *VariableName);
		break;
	}

	return hlaValue;
}

FString HLACodeGenerator::ResolveArrayToRtiTypeEncode(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType, const HLABaseType& ArrayDataType, const FString& VariableName, const FString& EncodedFieldName) const
{
	FString rtiEncode;
	FString elementTypeName = FString::Printf(TEXT("%s_ElementType"), *VariableName);
	FString elemType = FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(ArrayType.DataType));

	auto AppendArrayElementsBasic = [&](const HLABasicType& BasicType, const bool& IsEnumType = false)
		{
			FString arrayRtiType = (ArrayType.IsVariableArray) ? TEXT("HLAvariableArray") : TEXT("HLAfixedArray");
			FString arraySize = (ArrayType.IsVariableArray) ? TEXT("") : FString::Printf(TEXT(", %d"), ArrayType.FixedArrayCardinality);

			rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<rti1516_2025::%s> (*%s%s);\n"), *EncodedFieldName, *arrayRtiType, *elementTypeName, *arraySize);

			//Iterate through elements and append
			rtiEncode += FString::Printf(TEXT("        for (int i = 0; i < %s.Num(); ++i)\n"), *VariableName);
			rtiEncode += TEXT("        {\n");

			FString className = (BasicType.IsFomType) ? TEXT("FHLA_") : TEXT("rti1516_2025::");
			FString arrayAccessor = FString::Printf(TEXT("%s[i]"), *VariableName);

			if (IsEnumType)
			{
				arrayAccessor = FString::Printf(TEXT("static_cast<uint64_t>(%s[i])"), *VariableName);
			}
			else if (BasicType.PrimitiveType == HLAPrimitiveType::UINT16 && BasicType.Semantic == HLASemantic::OCTET)
			{
				rtiEncode += FString::Printf(TEXT("            uint16_t octetPairVal = static_cast<uint16_t>(%s);\n"), *arrayAccessor);
				rtiEncode += TEXT("            rti1516_2025::OctetPair pair (\n")
					TEXT("                static_cast<rti1516_2025::Octet>((octetPairVal >> 8) & 0xFF),\n")
					TEXT("                static_cast<rti1516_2025::Octet>(octetPairVal & 0xFF));\n");

				arrayAccessor = TEXT("pair");
			}

			rtiEncode += FString::Printf(TEXT("            auto* entryEnc = Out.Make<%s%s>(%s);\n"), *className, *BasicType.Name, *arrayAccessor);
			rtiEncode += (ArrayType.IsVariableArray)
				? FString::Printf(TEXT("            %s->addElementPointer(entryEnc);\n"), *EncodedFieldName)
				: FString::Printf(TEXT("            %s->setElementPointer(i, entryEnc);\n"), *EncodedFieldName);
			rtiEncode += TEXT("        }\n");
		};

	switch (ArrayDataType.GetKind())
	{
	case HLATypeKind::BASIC:
	{
		const HLABasicType& basicType = static_cast<const HLABasicType&>(ArrayDataType);

		rtiEncode += ResolveStructFieldToRtiTypeEncode(Registry, ArrayDataType, elementTypeName, false, elementTypeName);
		AppendArrayElementsBasic(basicType);
		break;
	}
	case HLATypeKind::SIMPLE:
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(ArrayDataType);

		rtiEncode += ResolveStructFieldToRtiTypeEncode(Registry, ArrayDataType, elementTypeName, false, elementTypeName);
		AppendArrayElementsBasic(simpleType.Representation);
		break;
	}
	case HLATypeKind::ENUM:
	{
		const HLAEnumType& enumType = static_cast<const HLAEnumType&>(ArrayDataType);

		rtiEncode += ResolveStructFieldToRtiTypeEncode(Registry, ArrayDataType, elementTypeName, false, elementTypeName);
		AppendArrayElementsBasic(enumType.Representation, true);
		break;
	}
	case HLATypeKind::ARRAY:
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		rtiEncode += FString::Printf(TEXT("        FHLAEncodedElement %s = %s::MakeDefault();\n"), *elementTypeName, *elemType);

		FString arrayRtiType = (ArrayType.IsVariableArray) ? TEXT("HLAvariableArray") : TEXT("HLAfixedArray");
		FString arraySize = (ArrayType.IsVariableArray) ? TEXT("") : FString::Printf(TEXT(", %d"), ArrayType.FixedArrayCardinality);

		rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<rti1516_2025::%s> (*%s.Root%s);\n"), *EncodedFieldName, *arrayRtiType, *elementTypeName, *arraySize);
		rtiEncode += FString::Printf(TEXT("        Out.Adopt(std::move(%s));\n"), *elementTypeName);

		//Iterate through elements and append
		rtiEncode += FString::Printf(TEXT("        for (int i = 0; i < %s.Num(); ++i)\n"), *VariableName);
		rtiEncode += TEXT("        {\n");
		rtiEncode += FString::Printf(TEXT("            FHLAEncodedElement entryEnc = %s[i].FormEncodedElement();\n"), *VariableName);
		rtiEncode += (ArrayType.IsVariableArray)
			? FString::Printf(TEXT("            %s->addElementPointer(entryEnc.Root);\n"), *EncodedFieldName)
			: FString::Printf(TEXT("            %s->setElementPointer(i, entryEnc.Root);\n"), *EncodedFieldName);
		rtiEncode += TEXT("            Out.Adopt(std::move(entryEnc));\n");
		rtiEncode += TEXT("        }\n");

		break;
	}

	return rtiEncode;
}

FString HLACodeGenerator::ResolveStructFieldToRtiTypeEncode(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableName, const bool& InitializeRtiType, FString& EncodedFieldName) const
{
	FString rtiEncode;
	EncodedFieldName = FString::Printf(TEXT("%s_Encoded"), *VariableName);

	auto AppendBasicRtiDeclaration = [&](const HLABasicType& BasicType, FString VariableDeclaration)
		{
			FString className = (BasicType.IsFomType) ? TEXT("FHLA_") : TEXT("rti1516_2025::");
			if (InitializeRtiType)
			{
				if (BasicType.PrimitiveType == HLAPrimitiveType::UINT16 && BasicType.Semantic == HLASemantic::OCTET)
				{
					rtiEncode += FString::Printf(TEXT("        uint16_t octetPairVal = static_cast<uint16_t>(%s);\n"), *VariableName);
					rtiEncode += TEXT("        rti1516_2025::OctetPair pair (\n")
						TEXT("            static_cast<rti1516_2025::Octet>((octetPairVal >> 8) & 0xFF),\n")
						TEXT("            static_cast<rti1516_2025::Octet>(octetPairVal & 0xFF));\n");

					rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s%s>(pair);\n"), *EncodedFieldName, *className, *BasicType.Name);
				}
				else
				{
					rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s%s>(%s);\n"), *EncodedFieldName, *className, *BasicType.Name, *VariableDeclaration);
				}
			}
			else
			{
				rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s%s>();\n"), *EncodedFieldName, *className, *BasicType.Name);
			}
		};

	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
	{
		const HLABasicType& basicType = static_cast<const HLABasicType&>(BaseType);

		AppendBasicRtiDeclaration(basicType, VariableName);
		break;
	}
	case HLATypeKind::SIMPLE:
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(BaseType);

		AppendBasicRtiDeclaration(simpleType.Representation, VariableName);
		break;
	}
	case HLATypeKind::ENUM:
	{
		const HLAEnumType& enumType = static_cast<const HLAEnumType&>(BaseType);

		FString varDeclaration = FString::Printf(TEXT("static_cast<uint64_t>(%s)"), *VariableName);
		AppendBasicRtiDeclaration(enumType.Representation, varDeclaration);
		break;
	}
	case HLATypeKind::ARRAY:
	{
		const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(BaseType);

		try
		{
			const HLABaseType& arrayDataType = Registry.FindDataType(arrayType.DataType);

			if (arrayDataType.GetKind() == HLATypeKind::ARRAY)
			{
				rtiEncode += FString::Printf(TEXT("        FHLAEncodedElement %s = %s.FormEncodedElement();\n"), *EncodedFieldName, *VariableName);
			}
			else
			{
				rtiEncode += ResolveArrayToRtiTypeEncode(Registry, arrayType, arrayDataType, VariableName, EncodedFieldName);
			}
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayType.DataType, *BaseType.Name);
		}
		break;
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		rtiEncode += FString::Printf(TEXT("        FHLAEncodedElement %s = %s.FormEncodedElement();\n"), *EncodedFieldName, *VariableName);
		break;
	}

	return rtiEncode;
}

FString HLACodeGenerator::ResolveDiscriminantToRtiTypeEncode(const HLAEnumType& EnumType, const FString& VariableName, const FString& EnumValue, FString& EncodedDiscriminantName) const
{
	FString rtiEncode;
	EncodedDiscriminantName = FString::Printf(TEXT("%s_Discriminant_Encoded"), *VariableName);

	FString varDeclaration = FString::Printf(TEXT("static_cast<uint64_t>(%s)"), *EnumValue);

	FString className = (EnumType.Representation.IsFomType) ? TEXT("FHLA_") : TEXT("rti1516_2025::");
	rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s%s>(%s);\n"), *EncodedDiscriminantName, *className, *EnumType.Representation.Name, *varDeclaration);

	return rtiEncode;
}

FString HLACodeGenerator::ResolveStructAutoRegister(const FString& StructName) const
{
	//Auto-registration block -- Registers the struct on startup by adding it to the struct factory for later lookup
	FString autoRegister = TEXT("namespace\n")
		TEXT("{\n");

	autoRegister += FString::Printf(TEXT("    void AssignFromValue_%s(void* Ptr, UHLAValue* Value)\n"), *StructName);
	autoRegister += TEXT("    {\n");
	autoRegister += FString::Printf(TEXT("        static_cast<FHLA_%s*>(Ptr)->operator=(Value);\n"), *StructName);
	autoRegister += TEXT("    }\n\n");

	autoRegister += FString::Printf(TEXT("    UHLAValue* ToHLAValue_%s(const void* Ptr)\n"), *StructName);
	autoRegister += TEXT("    {\n");
	autoRegister += FString::Printf(TEXT("        return static_cast<const FHLA_%s*>(Ptr)->ToHLAValue();\n"), *StructName);
	autoRegister += TEXT("    }\n\n");

	autoRegister += FString::Printf(TEXT("    FHLAEncodedElement FormEncodedElement_%s(const void* Ptr)\n"), *StructName);
	autoRegister += TEXT("    {\n");
	autoRegister += FString::Printf(TEXT("        return static_cast<const FHLA_%s*>(Ptr)->FormEncodedElement();\n"), *StructName);
	autoRegister += TEXT("    }\n\n");

	autoRegister += FString::Printf(TEXT("    struct FAutoRegisterStruct_%s\n"), *StructName);
	autoRegister += TEXT("    {\n");
	autoRegister += FString::Printf(TEXT("        FAutoRegisterStruct_%s()\n"), *StructName);
	autoRegister += TEXT("        {\n")
		TEXT("            FHLAStructTypeInfo Info\n")
		TEXT("            {\n");
	//Reference to the function to avoid calling it before the engine is ready
	autoRegister += FString::Printf(TEXT("                &FHLA_%s::StaticStruct,\n"), *StructName);
	autoRegister += FString::Printf(TEXT("                &AssignFromValue_%s,\n"), *StructName);
	autoRegister += FString::Printf(TEXT("                &ToHLAValue_%s,\n"), *StructName);
	autoRegister += FString::Printf(TEXT("                &FormEncodedElement_%s\n"), *StructName);
	autoRegister += TEXT("            };\n");
	autoRegister += FString::Printf(TEXT("            UHLAStructFactory::EnqueueRegistration(TEXT(\"%s\"), Info);\n"), *StructName);
	autoRegister += TEXT("        }\n")
		TEXT("    };\n");
	autoRegister += FString::Printf(TEXT("    static FAutoRegisterStruct_%s GAutoRegisterStruct_%s;\n"), *StructName, *StructName);
	autoRegister += TEXT("}\n\n");

	return autoRegister;
}

TArray<FString> HLACodeGenerator::TopologicalSortDataTypes(const HLATypeRegistry& Registry) const
{
	TMap<FString, TSet<FString>> dependencies;
	for (auto& structEntry : Registry.FixedTypes)
	{
		TSet<FString> deps;
		for (auto& structFieldEntry : structEntry.Value.Fields)
		{
			//Struct, array, variant dependencies affect ordering
			if (const auto& structDependencyEntry = Registry.FixedTypes.Find(structFieldEntry.DataType); structDependencyEntry)
			{
				deps.Add(structDependencyEntry->Name);
			}
			else if (const auto& arrayDependencyEntry = Registry.ArrayTypes.Find(structFieldEntry.DataType); arrayDependencyEntry)
			{
				try
				{
					const HLABaseType& dataTypeBaseType = Registry.FindDataType(arrayDependencyEntry->DataType);
					switch (dataTypeBaseType.GetKind())
					{
					case HLATypeKind::ARRAY:
						deps.Add(arrayDependencyEntry->Name);
						break;
					case HLATypeKind::VARIANT_RECORD:
					case HLATypeKind::FIXED_RECORD:
						deps.Add(dataTypeBaseType.Name);
						break;
					default:
						continue;
					}
				}
				catch (std::runtime_error ex)
				{
					UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the array %s in Fixed Record %s."), *arrayDependencyEntry->DataType, *arrayDependencyEntry->Name, *structEntry.Key);
				}
			}
			else if (const auto& variantDependencyEntry = Registry.VariantTypes.Find(structFieldEntry.DataType); variantDependencyEntry)
			{
				deps.Add(variantDependencyEntry->Name);
			}
		}
		dependencies.Add(structEntry.Key, deps);
	}

	for (auto& arrayEntry : Registry.ArrayTypes)
	{
		TSet<FString> deps;
		//We only want to make structs out of arrays that have array dependencies. TArrays cannot be nested in UE, so structs are needed of them
		if (const auto& arrayDependencyEntry = Registry.ArrayTypes.Find(arrayEntry.Value.DataType); arrayDependencyEntry)
		{
			deps.Add(arrayDependencyEntry->Name);
			dependencies.Add(arrayEntry.Key, deps);
		}
	}

	for (auto& variantEntry : Registry.VariantTypes)
	{
		TSet<FString> deps;
		for (auto& variantAlternativeEntry : variantEntry.Value.Alternatives)
		{
			//Struct, array, variant dependencies affect ordering
			if (const auto& structDependencyEntry = Registry.FixedTypes.Find(variantAlternativeEntry.DataType); structDependencyEntry)
			{
				deps.Add(structDependencyEntry->Name);
			}
			else if (const auto& arrayDependencyEntry = Registry.ArrayTypes.Find(variantAlternativeEntry.DataType); arrayDependencyEntry)
			{
				try
				{
					const HLABaseType& dataTypeBaseType = Registry.FindDataType(arrayDependencyEntry->DataType);
					switch (dataTypeBaseType.GetKind())
					{
					case HLATypeKind::ARRAY:
						deps.Add(arrayDependencyEntry->Name);
						break;
					case HLATypeKind::VARIANT_RECORD:
					case HLATypeKind::FIXED_RECORD:
						deps.Add(dataTypeBaseType.Name);
						break;
					default:
						continue;
					}
				}
				catch (std::runtime_error ex)
				{
					UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the array %s in Variant Record %s."), *arrayDependencyEntry->DataType, *arrayDependencyEntry->Name, *variantEntry.Key);
				}
			}
			else if (const auto& variantDependencyEntry = Registry.VariantTypes.Find(variantAlternativeEntry.DataType); variantDependencyEntry)
			{
				deps.Add(variantDependencyEntry->Name);
			}
		}
		dependencies.Add(variantEntry.Key, deps);
	}

	TArray<FString> sorted;
	TSet<FString> visited;

	for (auto& dependency : dependencies)
	{
		VisitDataType(dependency.Key, dependencies, visited, sorted);
	}

	return sorted;
}

void HLACodeGenerator::VisitDataType(const FString& Name, TMap<FString, TSet<FString>>& DataTypeDeps, TSet<FString>& Visited, TArray<FString>& Sorted) const
{
	if (Visited.Contains(Name))
	{
		return;
	}

	Visited.Add(Name);

	if (TSet<FString>* deps = DataTypeDeps.Find(Name))
	{
		for (auto& dep : *deps)
		{
			VisitDataType(dep, DataTypeDeps, Visited, Sorted);
		}
	}

	Sorted.Add(Name);
}

void HLACodeGenerator::GenerateFOMCode(const HLATypeRegistry& Registry, const FString& FOMFullFilePath)
{
	const UDISPluginSettings* disSettings = GetDefault<UDISPluginSettings>();

	FString basicBody, enumBody, structBody, allSources;

	FString outputDir = CreateDefaultOutputDirectory();
	if (outputDir.IsEmpty())
	{
		UE_LOG(LogHLACodeGen, Warning, TEXT("Failed to create default output directory for generated files at the GRILL DIS plugin's '\\Source\\DISRuntime\\Generated' folder. FOM Data type generation failed."));
		return;
	}

	//Basic Data
	for (auto& Basic : Registry.BasicTypes)
	{
		if (Basic.Value.IsFomType)
		{
			FString isBigEndian = (Basic.Value.BigEndian) ? TEXT("true") : TEXT("false");
			FString isSigned = (Basic.Value.IsSigned()) ? TEXT("true") : TEXT("false");
			basicBody += FString::Printf(TEXT("using FHLA_%s = THLACustomBasicData<%d, %s, %s>;\n"), *Basic.Value.Name, Basic.Value.GetByteSize(), *isBigEndian, *isSigned);
		}
	}

	WriteFile(outputDir, TEXT("HLAGen_BasicData.h"), EmitFileHeader({ TEXT("HLA/HLACustomBasicData.h") }) + basicBody);

	//Enums
	for (auto& Enum : Registry.EnumTypes)
	{
		enumBody += EmitEnum(Enum.Value);
	}

	WriteFile(outputDir, TEXT("HLAGen_Enums.h"), EmitFileHeader({ TEXT("CoreMinimal.h"), TEXT("HLAGen_Enums.generated.h") }) + enumBody);

	//Structs, Arrays, and Variants - topologically sorted
	TArray<FString> sortedDataTypeNames = TopologicalSortDataTypes(Registry);
	for (auto& dataTypeName : sortedDataTypeNames)
	{
		if (const auto& structEntry = Registry.FixedTypes.Find(dataTypeName); structEntry)
		{
			structBody += EmitStruct(Registry, *structEntry);
		}
		else if (const auto& variantEntry = Registry.VariantTypes.Find(dataTypeName); variantEntry)
		{
			structBody += EmitVariant(Registry, *variantEntry);
		}
		else if (const auto& arrayEntry = Registry.ArrayTypes.Find(dataTypeName); arrayEntry)
		{
			structBody += EmitArray(Registry, *arrayEntry);
		}
	}

	WriteFile(outputDir, TEXT("HLAGen_Structs.h"), EmitFileHeader({ TEXT("CoreMinimal.h"), TEXT("HLAGen_BasicData.h"), TEXT("HLAGen_Enums.h"), TEXT("HLA/HLAValue.h"),
		TEXT("HLA/HLAEncodedElement.h"), TEXT("HLA/HLAStructFactory.h"), TEXT("RTI/encoding/BasicDataElements.h"), TEXT("RTI/encoding/HLAfixedArray.h"), TEXT("RTI/encoding/HLAfixedRecord.h"),
		TEXT("RTI/encoding/HLAvariableArray.h"), TEXT("RTI/encoding/HLAvariantRecord.h"), TEXT("RTI/VariableLengthData.h"), TEXT("HLAGen_Structs.generated.h") }) + structBody);

	//Object classes
	for (auto& objectEntry : Registry.Objects)
	{
		//Only create the necessary object classes based on white/black lists
		if (ShouldSkipObjectClass(disSettings, objectEntry.Value))
		{
			continue;
		}

		FString header, source;

		FString safeName(objectEntry.Key);
		safeName = safeName.Replace(TEXT("."), TEXT("_"));

		//Remove the root from the class name. Would be redundant to include it everywhere since it adds nothing to the uniqueness
		TArray<FString> removeRoot;
		safeName.ParseIntoArray(removeRoot, TEXT("_"));
		if (removeRoot.Num() > 1)
		{
			removeRoot.RemoveAt(0);
			safeName = FString::Join(removeRoot, TEXT("_"));
		}

		EmitClass(Registry, safeName, objectEntry.Value.Attributes, TEXT("HLAObjectClassData"), TEXT("HLAGenObj_"), TEXT("HLAObjectClassFactory"), TEXT("GetAttribute"), header, source);

		WriteFile(outputDir, FString::Printf(TEXT("HLAGenObj_%s.h"), *safeName), header);
		WriteFile(outputDir, FString::Printf(TEXT("HLAGenObj_%s.cpp"), *safeName), source);
	}

	//Interaction Classes
	for (auto& interaction : Registry.Interactions)
	{
		//Only create the necessary interaction classes based on white/black lists
		if (ShouldSkipInteractionClass(disSettings, interaction.Value))
		{
			continue;
		}

		FString header, source;

		FString safeName(interaction.Key);
		safeName = safeName.Replace(TEXT("."), TEXT("_"));

		//Remove the root from the class name. Would be redundant to include it everywhere since it adds nothing to the uniqueness
		TArray<FString> removeRoot;
		safeName.ParseIntoArray(removeRoot, TEXT("_"));
		if (removeRoot.Num() > 1)
		{
			removeRoot.RemoveAt(0);
			safeName = FString::Join(removeRoot, TEXT("_"));
		}

		EmitClass(Registry, safeName, interaction.Value.Parameters, TEXT("HLAInteractionData"), TEXT("HLAGenInt_"), TEXT("HLAInteractionFactory"), TEXT("GetParameter"), header, source);

		WriteFile(outputDir, FString::Printf(TEXT("HLAGenInt_%s.h"), *safeName), header);
		WriteFile(outputDir, FString::Printf(TEXT("HLAGenInt_%s.cpp"), *safeName), source);
	}

	//Write meta file for stale detection
	WriteMetaFile(Registry, outputDir, FOMFullFilePath);
}

FString HLACodeGenerator::SanitizeIdentifier(const FString& RawName) const
{
	if (RawName.IsEmpty())
	{
		return TEXT("Unknown");
	}

	FString result;
	result.Reserve(RawName.Len() + 4);

	//Replace special characters with underscores
	static const TSet<TCHAR> Separators = {
		TEXT(' '), TEXT('.'), TEXT('-'), TEXT('/'),	TEXT('\\'), TEXT(':'),
		TEXT('('), TEXT(')'), TEXT('['), TEXT(']'), TEXT('{'), TEXT('}'),
		TEXT('<'), TEXT('>'), TEXT(','), TEXT(';'),	TEXT('!'), TEXT('?'),
		TEXT('@'), TEXT('#'), TEXT('%'), TEXT('^'), TEXT('&'), TEXT('*'),
		TEXT('+'), TEXT('='), TEXT('~'), TEXT('`'),	TEXT('\''), TEXT('"')
	};

	bool bLastWasUnderscore = false;
	for (TCHAR Char : RawName)
	{
		if (Separators.Contains(Char) || Char == TEXT('_'))
		{
			if (!bLastWasUnderscore)
			{
				result += TEXT('_');
			}
			bLastWasUnderscore = true;
		}
		else
		{
			result += Char;
			bLastWasUnderscore = false;
		}
	}

	//Strip leading and trailing underscores
	result = result.TrimChar(TEXT('_'));

	//Prefix with HLA_ if the result starts with a digit
	if (result.Len() > 0 && FChar::IsDigit(result[0]))
	{
		result = TEXT("HLA_") + result;
	}

	//Double check string is not empty after sanitizing
	if (result.IsEmpty())
	{
		return TEXT("HLA_Unknown");
	}

	//Check against reserved keywords
	if (ReservedKeywords.Contains(result))
	{
		result += TEXT("_");
	}

	return result;
}

FString HLACodeGenerator::SanitizePascal(const FString& RawName) const
{
	//TODO: Investigate sanitizing further. Ex: No leading digits, accented letters, different languages characters, etc
	FString sanitized = SanitizeIdentifier(RawName);

	//Preserve the reserved-keyword suffix if present
	bool bHadSuffix = sanitized.EndsWith(TEXT("_"));
	if (bHadSuffix)
	{
		sanitized = sanitized.LeftChop(1);
	}

	TArray<FString> words;
	sanitized.ParseIntoArray(words, TEXT("_"), true);

	FString result;
	result.Reserve(sanitized.Len());

	for (int i = 0; i < words.Num(); ++i)
	{
		if (words[i].IsEmpty())
		{
			continue;
		}

		FString temp = words[i];
		temp[0] = FChar::ToUpper(temp[0]);
		result += temp;

		if (i < words.Num() - 1)
		{
			result += TEXT("_");
		}
	}

	if (bHadSuffix) result += TEXT("_");
	return result.IsEmpty() ? TEXT("Unknown") : result;
}

bool HLACodeGenerator::ShouldSkipObjectClass(const UDISPluginSettings* DisSettings, const HLAObject& ObjClass) const
{
	switch (DisSettings->ObjectFilter)
	{
	case EClassFilter::IgnoreBlacklisted:
		return (!DisSettings->ObjectClassBlacklist.IsEmpty() && DisSettings->ObjectClassBlacklist.Contains(ObjClass.FullName));
	case EClassFilter::OnlyWhitelisted:
		return (!DisSettings->ObjectClassWhitelist.IsEmpty() && !DisSettings->ObjectClassWhitelist.Contains(ObjClass.FullName));
	default:
		return false;
	}
}

bool HLACodeGenerator::ShouldSkipInteractionClass(const UDISPluginSettings* DisSettings, const HLAInteraction& IntClass) const
{
	switch (DisSettings->InteractionFilter)
	{
	case EClassFilter::IgnoreBlacklisted:
		return (!DisSettings->InteractionClassBlacklist.IsEmpty() && DisSettings->InteractionClassBlacklist.Contains(IntClass.FullName));
	case EClassFilter::OnlyWhitelisted:
		return (!DisSettings->InteractionClassWhitelist.IsEmpty() && !DisSettings->InteractionClassWhitelist.Contains(IntClass.FullName));
	default:
		return false;
	}
}

FString HLACodeGenerator::EmitFileHeader(const TArray<FString>& Includes) const
{
	FString Out;
	Out += TEXT("//Auto-generated by HLACodeGenerator - DO NOT EDIT\n\n");
	Out += TEXT("#pragma once\n");
	for (auto& Inc : Includes)
	{
		Out += FString::Printf(TEXT("#include \"%s\"\n"), *Inc);
	}
	Out += TEXT("\n");
	return Out;
}

FString HLACodeGenerator::EmitEnum(const HLAEnumType& EnumType) const
{
	FString enumBody;

	//Make sure an enum 0 entry always exists. Avoids Unreal Engine warnings
	if (!EnumType.EnumEntries.Contains(0))
	{
		enumBody += FString::Printf(
			TEXT("    HLA_GeneratedDefault = 0,\n"));
	}

	for (auto& enumEntry : EnumType.EnumEntries)
	{
		enumBody += FString::Printf(
			TEXT("    %s = %d,\n"), *SanitizeIdentifier(enumEntry.Value), enumEntry.Key);
	}

	FString enumHeader = FString::Printf(
		TEXT("//HLA Enumerated Type: %s (%s)\n"),
		*FString(EnumType.Name), *HLABasicTypeToCppType(EnumType.Representation));
	enumHeader += (EnumType.Representation.BitSize > 8) ? TEXT("//Value size is beyond range of uint8. Cannot make BlueprintType\nUENUM()\n") : TEXT("UENUM(BlueprintType)\n");

	enumHeader += FString::Printf(TEXT("enum class EHLA_%s : uint%d\n{\n"), *SanitizePascal(EnumType.Name), EnumType.Representation.BitSize);

	return enumHeader + enumBody + TEXT("};\n\n");
}

FString HLACodeGenerator::EmitArray(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType) const
{
	FString out;
	FString sanitizedName = SanitizePascal(ArrayType.Name);
	FString cppArrayName = FString::Printf(TEXT("FHLA_%s"), *sanitizedName);

	try
	{
		const HLABaseType& arrayDataTypeBaseType = Registry.FindDataType(ArrayType.DataType);

		out += FString::Printf(TEXT("//HLA Array Record: %s\n"), *FString(ArrayType.Name));
		out += TEXT("USTRUCT(BlueprintType)\n");
		out += FString::Printf(TEXT("struct %s\n{\n"), *cppArrayName);
		out += TEXT("    GENERATED_BODY()\n\n");
		out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");

		FString variableType;
		if (arrayDataTypeBaseType.GetKind() == HLATypeKind::ARRAY)
		{
			variableType = FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(arrayDataTypeBaseType.Name));
		}
		else
		{
			variableType = ResolveToCppDeclaration(Registry, arrayDataTypeBaseType, false);
		}

		FString varName = SanitizeIdentifier(ArrayType.DataType);
		out += FString::Printf(TEXT("    TArray<%s> %s{};\n\n"),
			*variableType,
			*varName);

		out += TEXT("    void operator= (UHLAValue* InValue)\n")
			TEXT("    {\n");

		out += ResolveArrayToOverloadAssignment(Registry, arrayDataTypeBaseType, variableType, varName, false);
		out += TEXT("    }\n\n");

		out += TEXT("    FHLAEncodedElement FormEncodedElement() const\n")
			TEXT("    {\n")
			TEXT("        FHLAEncodedElement Out;\n");

		FString encodedFieldName = FString::Printf(TEXT("%s_Encoded"), *varName);
		out += ResolveArrayToRtiTypeEncode(Registry, ArrayType, arrayDataTypeBaseType, varName, encodedFieldName);
		out += FString::Printf(TEXT("        Out.Root = %s;\n"), *encodedFieldName);
		out += TEXT("        return Out;\n")
			TEXT("    }\n\n")
			TEXT("    rti1516_2025::VariableLengthData Encode() const\n")
			TEXT("    {\n")
			TEXT("        return FormEncodedElement().Encode();\n")
			TEXT("    }\n\n")
			TEXT("    UHLAValue* ToHLAValue() const\n")
			TEXT("    {\n")
			TEXT("        UHLAValue* result = NewObject<UHLAValue>();\n");

		out += ResolveArrayToHlaValue(Registry, arrayDataTypeBaseType, varName, false);

		out += TEXT("        return result;\n")
			TEXT("    }\n\n")
			TEXT("    static FHLAEncodedElement MakeDefault()\n")
			TEXT("    {\n");
		out += FString::Printf(TEXT("        %s defaultValue;\n"), *cppArrayName);
		out += TEXT("        return defaultValue.FormEncodedElement();\n")
			TEXT("    }\n};\n\n");
		out += ResolveStructAutoRegister(sanitizedName);
	}
	catch (std::runtime_error ex)
	{
		UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for Fixed Type %s in given FOM XML."), *ArrayType.DataType, *ArrayType.Name);
	}

	return out;
}

FString HLACodeGenerator::EmitStruct(const HLATypeRegistry& Registry, const HLAFixedType& FixedType) const
{
	FString out;
	FString sanitizedName = SanitizePascal(FixedType.Name);
	FString cppStructName = FString::Printf(TEXT("FHLA_%s"), *sanitizedName);

	out += FString::Printf(TEXT("//HLA Fixed Record: %s\n"), *FString(FixedType.Name));
	out += TEXT("USTRUCT(BlueprintType)\n");
	out += FString::Printf(TEXT("struct %s\n{\n"), *cppStructName);
	out += TEXT("    GENERATED_BODY()\n\n");

	FString operatorOverload = TEXT("    void operator= (UHLAValue* InValue)\n")
		TEXT("    {\n");

	FString formEncodedElement = TEXT("    FHLAEncodedElement FormEncodedElement() const\n")
		TEXT("    {\n")
		TEXT("        FHLAEncodedElement Out;\n")
		TEXT("        auto* encodedStruct = Out.Make<rti1516_2025::HLAfixedRecord>();\n");

	FString encode = TEXT("    rti1516_2025::VariableLengthData Encode() const\n")
		TEXT("    {\n")
		TEXT("        return FormEncodedElement().Encode();\n")
		TEXT("    }\n\n");

	FString toHlaValue = TEXT("    UHLAValue* ToHLAValue() const\n")
		TEXT("    {\n")
		TEXT("        UHLAValue* result = NewObject<UHLAValue>();\n");

	FString makeDefault = TEXT("    static FHLAEncodedElement MakeDefault()\n")
		TEXT("    {\n");
	makeDefault += FString::Printf(TEXT("        %s defaultValue;\n"), *cppStructName);
	makeDefault += TEXT("        return defaultValue.FormEncodedElement();\n")
		TEXT("    }\n");

	for (auto& structFieldEntry : FixedType.Fields)
	{
		try
		{
			const HLABaseType& structFieldBaseType = Registry.FindDataType(structFieldEntry.DataType);

			FString structFieldCpp = ResolveToCppDeclaration(Registry, structFieldBaseType);
			FString structFieldId = SanitizeIdentifier(structFieldEntry.Name);

			out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");
			out += FString::Printf(TEXT("    %s %s{};\n\n"),
				*structFieldCpp,
				*structFieldId);

			operatorOverload += ResolveStructFieldToOverloadAssignment(Registry, structFieldBaseType, structFieldCpp, structFieldId);

			FString encodedFieldName;
			formEncodedElement += ResolveStructFieldToRtiTypeEncode(Registry, structFieldBaseType, structFieldId, true, encodedFieldName);

			toHlaValue += ResolveStructFieldToHlaValue(Registry, structFieldBaseType, structFieldId);

			switch (structFieldBaseType.GetKind())
			{
			case HLATypeKind::BASIC:
			case HLATypeKind::SIMPLE:
			case HLATypeKind::ENUM:
				formEncodedElement += FString::Printf(TEXT("        encodedStruct->appendElementPointer(%s);\n"), *encodedFieldName);
				break;
			case HLATypeKind::ARRAY:
			{
				const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(structFieldBaseType);
				try
				{
					const HLABaseType& arrayDataType = Registry.FindDataType(arrayType.DataType);

					if (arrayDataType.GetKind() == HLATypeKind::ARRAY)
					{
						formEncodedElement += FString::Printf(TEXT("        encodedStruct->appendElementPointer(%s.Root);\n"), *encodedFieldName);
						formEncodedElement += FString::Printf(TEXT("        Out.Adopt(std::move(%s));\n"), *encodedFieldName);
					}
					else
					{
						formEncodedElement += FString::Printf(TEXT("        encodedStruct->appendElementPointer(%s);\n"), *encodedFieldName);
					}
				}
				catch (std::runtime_error ex)
				{
					UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayType.DataType, *structFieldBaseType.Name);
				}
				break;
			}
			case HLATypeKind::FIXED_RECORD:
			case HLATypeKind::VARIANT_RECORD:
				formEncodedElement += FString::Printf(TEXT("        encodedStruct->appendElementPointer(%s.Root);\n"), *encodedFieldName);
				formEncodedElement += FString::Printf(TEXT("        Out.Adopt(std::move(%s));\n"), *encodedFieldName);
				break;
			}
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for Fixed Type %s in given FOM XML."), *structFieldEntry.DataType, *FixedType.Name);
		}
	}

	operatorOverload += TEXT("    }\n\n");
	formEncodedElement += TEXT("        Out.Root = encodedStruct;\n")
		TEXT("        return Out;\n")
		TEXT("    }\n\n");
	toHlaValue += TEXT("        return result;\n")
		TEXT("    }\n\n");

	out += operatorOverload + formEncodedElement + encode + toHlaValue + makeDefault + TEXT("};\n\n");
	out += ResolveStructAutoRegister(sanitizedName);

	return out;
}

FString HLACodeGenerator::EmitVariant(const HLATypeRegistry& Registry, const HLAVariantType& Variant) const
{
	FString out;
	FString name(Variant.Name);
	FString discriminantDataType(Variant.DiscriminantDataType);
	FString sanitizedPascalName = SanitizePascal(name);
	FString cppStructName = FString::Printf(TEXT("FHLA_%s"), *sanitizedPascalName);

	out += FString::Printf(TEXT("//HLA Variant Record: %s\n"), *name);
	out += TEXT("USTRUCT(BlueprintType)\n");
	out += FString::Printf(TEXT("struct %s\n{\n    GENERATED_BODY()\n\n"), *cppStructName);

	FString operatorOverload = TEXT("    void operator= (UHLAValue* InValue)\n")
		TEXT("    {\n");

	FString sanitizedEnumName = SanitizePascal(discriminantDataType);
	FString sanitizedIdentifierName = SanitizeIdentifier(name);
	FString cppDiscriminantName = FString::Printf(TEXT("%s_Discriminant"), *sanitizedIdentifierName);

	//Discriminant - always typed
	out += TEXT("    //Discriminant - check this before reading alternatives\n");
	out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");
	out += FString::Printf(TEXT("    EHLA_%s %s{};\n\n"),
		*sanitizedEnumName,
		*cppDiscriminantName);

	operatorOverload += FString::Printf(TEXT("        %s = static_cast<EHLA_%s>(InValue->AsEnumValue());\n"),
		*cppDiscriminantName,
		*sanitizedEnumName);

	FString formEncodedElement = TEXT("    FHLAEncodedElement FormEncodedElement() const\n")
		TEXT("    {\n")
		TEXT("        FHLAEncodedElement Out;\n");

	const HLAEnumType& variantEnumType = Registry.EnumTypes.FindRef(Variant.DiscriminantDataType);
	FString discriminantName;
	formEncodedElement += ResolveStructFieldToRtiTypeEncode(Registry, variantEnumType, TEXT("discriminantPrototype"), false, discriminantName);
	formEncodedElement += FString::Printf(TEXT("        auto* encodedStruct = Out.Make<rti1516_2025::HLAvariantRecord>(*%s);\n"), *discriminantName);

	FString encode = TEXT("    rti1516_2025::VariableLengthData Encode() const\n")
		TEXT("    {\n")
		TEXT("        return FormEncodedElement().Encode();\n")
		TEXT("    }\n\n");

	FString toHlaValue = TEXT("    UHLAValue* ToHLAValue() const\n")
		TEXT("    {\n")
		TEXT("        UHLAValue* result = NewObject<UHLAValue>();\n");

	toHlaValue += ResolveStructFieldToHlaValue(Registry, variantEnumType, cppDiscriminantName);

	FString makeDefault = TEXT("    static FHLAEncodedElement MakeDefault()\n")
		TEXT("    {\n");
	makeDefault += FString::Printf(TEXT("        %s defaultValue;\n"), *cppStructName);
	makeDefault += TEXT("        return defaultValue.FormEncodedElement();\n")
		TEXT("    }\n");

	for (auto& Alt : Variant.Alternatives)
	{
		try
		{
			const HLABaseType& alternativeBaseType = Registry.FindDataType(Alt.DataType);
			FString altCpp = ResolveToCppDeclaration(Registry, alternativeBaseType);
			FString altId = SanitizeIdentifier(Alt.Name);

			FString encodedFieldName;
			formEncodedElement += ResolveStructFieldToRtiTypeEncode(Registry, alternativeBaseType, altId, true, encodedFieldName);

			toHlaValue += ResolveStructFieldToHlaValue(Registry, alternativeBaseType, altId);

			FString fieldToAppendToFormEncodedElement;
			FString rootAppend;
			switch (alternativeBaseType.GetKind())
			{
			case HLATypeKind::ARRAY:
			{
				const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(alternativeBaseType);
				try
				{
					const HLABaseType& arrayDataType = Registry.FindDataType(arrayType.DataType);

					if (arrayDataType.GetKind() == HLATypeKind::ARRAY)
					{
						fieldToAppendToFormEncodedElement += FString::Printf(TEXT("        Out.Adopt(std::move(%s));\n"), *encodedFieldName);
						rootAppend = TEXT(".Root");
					}
				}
				catch (std::runtime_error ex)
				{
					UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayType.DataType, *alternativeBaseType.Name);
				}
				break;
			}
			case HLATypeKind::FIXED_RECORD:
			case HLATypeKind::VARIANT_RECORD:
				fieldToAppendToFormEncodedElement += FString::Printf(TEXT("        Out.Adopt(std::move(%s));\n"), *encodedFieldName);
				rootAppend = TEXT(".Root");
				break;
			default:
				break;
			}

			for (FString enumEntry : Alt.Enumerators)
			{
				FString enumValueName = SanitizeIdentifier(enumEntry);
				FString enumValue = FString::Printf(TEXT("EHLA_%s::%s"), *sanitizedEnumName, *enumValueName);

				out += FString::Printf(
					TEXT("    //Active when %s == %s\n"),
					*SanitizeIdentifier(discriminantDataType),
					*enumValue);

				FString associatedDiscriminant;
				formEncodedElement += ResolveDiscriminantToRtiTypeEncode(variantEnumType, enumValueName, enumValue, associatedDiscriminant);
				formEncodedElement += FString::Printf(TEXT("        encodedStruct->addVariantPointer(*%s, %s%s);\n"), *associatedDiscriminant, *encodedFieldName, *rootAppend);
			}

			formEncodedElement += fieldToAppendToFormEncodedElement;

			out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");
			out += FString::Printf(TEXT("    %s %s{};\n\n"),
				*altCpp,
				*altId);

			operatorOverload += ResolveStructFieldToOverloadAssignment(Registry, alternativeBaseType, altCpp, altId);
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for Variant Type %s in given FOM XML."), *Alt.DataType, *Variant.Name);
		}
	}

	operatorOverload += TEXT("    }\n\n");

	FString encodedDiscriminant;
	formEncodedElement += ResolveDiscriminantToRtiTypeEncode(variantEnumType, sanitizedIdentifierName, cppDiscriminantName, encodedDiscriminant);
	formEncodedElement += FString::Printf(TEXT("        encodedStruct->setDiscriminant(*%s);\n"), *encodedDiscriminant);
	formEncodedElement += TEXT("        Out.Root = encodedStruct;\n")
		TEXT("        return Out;\n")
		TEXT("    }\n\n");

	toHlaValue += TEXT("        return result;\n")
		TEXT("    }\n\n");

	out += operatorOverload + formEncodedElement + encode + toHlaValue + makeDefault + TEXT("};\n\n");
	out += ResolveStructAutoRegister(sanitizedPascalName);

	return out;
}

template <typename Map>
void HLACodeGenerator::EmitClass(const HLATypeRegistry& Registry, const FString& FOMClassName, const Map& FieldData,
	const FString& ParentClassName, const FString& GeneratedPrefix, const FString& FactoryClassName, const FString& AccessorFunctionName, FString& OutHeader, FString& OutSource) const
{
	FString pascalName = SanitizePascal(FOMClassName);
	FString generatedClassName = (GeneratedPrefix + pascalName);

	//Header file header
	OutHeader = EmitFileHeader({ TEXT("CoreMinimal.h"), FString::Printf(TEXT("HLA/%s.h"), *ParentClassName), TEXT("HLAGen_Structs.h"), FString::Printf(TEXT("%s.generated.h"), *generatedClassName) });
	OutHeader += FString::Printf(TEXT("//HLA Object Class: %s\n"), *FOMClassName);

	OutHeader += TEXT("UCLASS(BlueprintType)\n");
	OutHeader += FString::Printf(TEXT("class U%s : public U%s\n{\n"), *generatedClassName, *ParentClassName);
	OutHeader += TEXT("    GENERATED_BODY()\npublic:\n\n");

	for (auto& entry : FieldData)
	{
		try
		{
			const HLABaseType& baseType = Registry.FindDataType(entry.Value.DataType);

			FString cppType = ResolveToCppDeclaration(Registry, baseType);

			OutHeader += TEXT("    UPROPERTY(BlueprintReadOnly, Category=\"HLA\")\n");
			OutHeader += FString::Printf(TEXT("    %s %s{};\n\n"),
				*cppType, *SanitizeIdentifier(FString(entry.Key)));
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for class %s in given FOM XML."), *entry.Value.DataType, *FOMClassName);
		}
	}

	OutHeader += TEXT("private:\n")
		TEXT("    virtual void PostDecode() override;\n};\n");

	//Source file header
	OutSource += EmitFileHeader({ FString::Printf(TEXT("%s.h"), *generatedClassName), TEXT("HLA/HLAValue.h"), FString::Printf(TEXT("HLA/%s.h"), *FactoryClassName) });

	//PostDecode implementation
	OutSource += FString::Printf(TEXT("void U%s::PostDecode()\n{\n"), *generatedClassName);
	for (auto& entry : FieldData)
	{
		try
		{
			const HLABaseType& fieldBaseType = Registry.FindDataType(entry.Value.DataType);
			EmitPostDecodeField(Registry, AccessorFunctionName, entry.Key, fieldBaseType, OutSource);
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the field %s."), *entry.Value.DataType, *entry.Key);
		}
	}
	OutSource += TEXT("}\n\n");

	//Auto-registration block -- Registers the class on startup by adding it to the object/interaction factory for later lookup
	OutSource += FString::Printf(
		TEXT("namespace\n{\n")
		TEXT("    struct FAutoRegister_%s\n    {\n")
		TEXT("        FAutoRegister_%s()\n        {\n")
		TEXT("            U%s::EnqueueRegistration(\n")
		TEXT("                TEXT(\"%s\"),\n")
		TEXT("                &U%s::StaticClass);\n") //Reference to the function to avoid calling it before the engine is ready
		TEXT("        }\n    };\n")
		TEXT("    static FAutoRegister_%s GAutoRegister_%s;\n}\n"),
		*pascalName, *pascalName, *FactoryClassName, *FOMClassName, *generatedClassName, *pascalName, *pascalName);
}

void HLACodeGenerator::EmitPostDecodeField(const HLATypeRegistry& Registry, const FString& AccessorFunctionName, const FString& FieldName, const HLABaseType& FieldBaseType, FString& Out) const
{
	FString safeField = SanitizeIdentifier(FieldName);

	Out += FString::Printf(TEXT("    if (UHLAValue* Val = ")
		TEXT("%s(TEXT(\"%s\")))\n"), *AccessorFunctionName, *FieldName);
	switch (FieldBaseType.GetKind())
	{
	case HLATypeKind::BASIC:
		Out += FString::Printf(TEXT("        %s = Val%s;\n\n"),
			*safeField, *HLABasicTypeToAccessor(static_cast<const HLABasicType&>(FieldBaseType)));
		break;
	case HLATypeKind::SIMPLE:
		Out += FString::Printf(TEXT("        %s = Val%s;\n\n"),
			*safeField, *HLABasicTypeToAccessor(static_cast<const HLASimpleType&>(FieldBaseType).Representation));
		break;
	case HLATypeKind::ENUM:
	{
		HLAEnumType enumType = static_cast<const HLAEnumType&>(FieldBaseType);

		//Enum representations over uint8 are not supported within Unreal Engine blueprints. Just represent as int32 in this case
		Out += (enumType.Representation.BitSize > 8) ?
			FString::Printf(TEXT("        %s = Val->AsEnumValue();\n\n"), *safeField) :
			FString::Printf(TEXT("        %s = static_cast<%s>(Val->AsEnumValue());\n\n"),
				*safeField, *ResolveToCppDeclaration(Registry, FieldBaseType));
		break;
	}
	case HLATypeKind::ARRAY:
	{
		FString arrayDataType = static_cast<const HLAArrayType&>(FieldBaseType).DataType;

		try
		{
			const HLABaseType& attributeArrayType = Registry.FindDataType(arrayDataType);

			if (attributeArrayType.GetKind() == HLATypeKind::ARRAY)
			{
				Out += FString::Printf(TEXT("        %s = Val;\n\n"), *safeField);
			}
			else
			{
				Out += TEXT("    {\n");

				FString accessor = ResolveAccessor(attributeArrayType);
				FString cppType = ResolveToCppDeclaration(Registry, FieldBaseType, false);
				Out += FString::Printf(TEXT("        %s.Empty();\n"), *safeField);
				Out += TEXT("        for (auto& arrayEntry : Val->ArrayElements)\n");

				if (accessor.IsEmpty())
				{
					Out += TEXT("        {\n");
					Out += FString::Printf(TEXT("            %s& itemToAdd = %s.AddDefaulted_GetRef();\n"), *cppType, *safeField);
					Out += TEXT("            itemToAdd = arrayEntry;\n")
						TEXT("        }\n");
				}
				else
				{
					Out += (attributeArrayType.GetKind() == HLATypeKind::ENUM) ?
						FString::Printf(TEXT("            %s.Add(static_cast<%s>(arrayEntry%s));\n\n"), *safeField, *cppType, *accessor) :
						FString::Printf(TEXT("            %s.Add(arrayEntry%s);\n\n"), *safeField, *accessor);
				}

				Out += TEXT("    }\n\n");
			}
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayDataType, *FieldName);
		}
		break;
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		Out += FString::Printf(TEXT("        %s = Val;\n\n"), *safeField);
		break;
	}
}

//TODO: Add an encode field for object and interaction classes -- May be handy for blueprint usage

void HLACodeGenerator::WriteFile(const FString& OutputDir, const FString& FileName, const FString& Content) const
{
	FString fullPath = FPaths::Combine(OutputDir, FileName);
	if (!FFileHelper::SaveStringToFile(Content, *fullPath))
	{
		UE_LOG(LogHLACodeGen, Error, TEXT("Failed to write: %s"), *fullPath);
	}
	else
	{
		UE_LOG(LogHLACodeGen, Log, TEXT("Wrote: %s"), *fullPath);
	}
}

void HLACodeGenerator::WriteMetaFile(const HLATypeRegistry& Registry, const FString& OutputDir, const FString& FOMFullFilePath) const
{
	FString hash = HashFile(FOMFullFilePath);
	FString meta = FString::Printf(
		TEXT("{\n")
		TEXT("    \"FOMHash\": \"%s\",\n")
		TEXT("    \"GeneratedAt\": \"%s\",\n")
		TEXT("    \"EnumCount\": %d,\n")
		TEXT("    \"StructCount\": %d,\n")
		TEXT("    \"VariantCount\": %d,\n")
		TEXT("    \"ObjectClassCount\": %d,\n")
		TEXT("    \"InteractionClassCount\": %d,\n")
		TEXT("    \"FOMPath\": \"%s\"\n")
		TEXT("}\n"),
		*hash,
		*FDateTime::UtcNow().ToString(),
		Registry.EnumTypes.Num(),
		Registry.FixedTypes.Num(),
		Registry.VariantTypes.Num(),
		Registry.Objects.Num(),
		Registry.Interactions.Num(),
		*FOMFullFilePath.Replace(TEXT("\\"), TEXT("/")));

	WriteFile(OutputDir, TEXT("HLA_Generated.meta"), meta);
}

FString HLACodeGenerator::HashFile(const FString& FilePath)
{
	FString content;
	if (!FFileHelper::LoadFileToString(content, *FilePath))
	{
		return TEXT("invalid");
	}
	return FMD5::HashAnsiString(*content);
}

FString HLACodeGenerator::ReadStoredHash()
{
	//Get the location of the GRILL DIS Plugin folder
	TSharedPtr<IPlugin> GrillDIS = IPluginManager::Get().FindPlugin("GRILLDISForUnreal");

	if (GrillDIS)
	{
		FString OutputDir = FPaths::ConvertRelativePathToFull(GrillDIS->GetBaseDir().Append("\\Source\\DISRuntime\\Generated"));
		FString metaPath = FPaths::Combine(OutputDir, TEXT("HLA_Generated.meta"));
		FString content;
		if (!FFileHelper::LoadFileToString(content, *metaPath))
		{
			return TEXT("");
		}

		//Simple parse - find "FOMHash": "..."
		FRegexPattern pattern(TEXT("\"FOMHash\":\\s*\"([^\"]+)\""));
		FRegexMatcher matcher(pattern, content);
		if (matcher.FindNext())
		{
			return matcher.GetCaptureGroup(1);
		}
	}

	return TEXT("");
}

bool HLACodeGenerator::CompareStoredHash(const FString& FilePathToCompareAgainst)
{
	FString newHash = HashFile(FilePathToCompareAgainst);
	FString currentHash = ReadStoredHash();

	return (newHash == currentHash);
}
