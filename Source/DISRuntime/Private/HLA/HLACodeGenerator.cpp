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
	case HLASemantic::BYTE:
		return "uint8";
	case HLASemantic::BOOL:
		return "bool";
	case HLASemantic::CHAR:
		return "FString";
	case HLASemantic::WCHAR:
		return "FString";
	case HLASemantic::OCTET:
		return "uint8";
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
	case HLASemantic::BYTE:
		return "->AsUInt8()";
	case HLASemantic::BOOL:
		return "->AsBool()";
	case HLASemantic::CHAR:
		return "->AsString()";
	case HLASemantic::WCHAR:
		return "->AsString()";
	case HLASemantic::OCTET:
		return "->AsUInt8()";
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
		return TEXT("->AsInt32()");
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

		if (const auto& arrayDependencyEntry = Registry.ArrayTypes.Find(arrayDataType); arrayDependencyEntry)
		{
			elemType = FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(arrayDataType));
		}
		else
		{
			try
			{
				const HLABaseType& arrayDataBaseType = Registry.FindDataType(arrayDataType);
				elemType = ResolveToCppDeclaration(Registry, arrayDataBaseType);
			}
			catch (std::runtime_error ex)
			{
				UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayDataType, *BaseType.Name);
			}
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

FString HLACodeGenerator::ResolveStructFieldToOverloadAssignment(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableName) const
{
	FString operatorOverload;
	FString cppType = ResolveToCppDeclaration(Registry, BaseType, false);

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
			FString::Printf(TEXT("        %s = (*InValue->StructFields.Find(\"%s\"))->AsInt32();\n"), *VariableName, *cppType) :
			FString::Printf(TEXT("        %s = static_cast<%s>((*InValue->StructFields.Find(\"%s\"))->AsInt32());\n"),
				*VariableName, *cppType, *VariableName);
		break;
	}
	case HLATypeKind::ARRAY:
	{
		FString arrayDataType = static_cast<const HLAArrayType&>(BaseType).DataType;

		try
		{
			const HLABaseType& baseTypeArrayType = Registry.FindDataType(arrayDataType);

			FString accessor = ResolveAccessor(baseTypeArrayType);
			operatorOverload += FString::Printf(TEXT("        %s.Empty();\n"), *VariableName);
			operatorOverload += FString::Printf(TEXT("        for (auto& arrayEntry : (*InValue->StructFields.Find(\"%s\"))->ArrayElements)\n"), *VariableName);

			if (accessor.IsEmpty())
			{
				operatorOverload += TEXT("        {\n");
				operatorOverload += FString::Printf(TEXT("            %s& itemToAdd = %s.AddDefaulted_GetRef();\n"), *cppType, *VariableName);
				operatorOverload += FString::Printf(TEXT("            itemToAdd = arrayEntry;\n"), *VariableName, *accessor);
				operatorOverload += TEXT("        }\n");
			}
			else
			{
				operatorOverload += (baseTypeArrayType.GetKind() == HLATypeKind::ENUM) ?
					FString::Printf(TEXT("            %s.Add(static_cast<%s>(arrayEntry%s));\n\n"), *VariableName, *cppType, *accessor) :
					FString::Printf(TEXT("            %s.Add(arrayEntry%s);\n\n"), *VariableName, *accessor);
			}
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayDataType, *BaseType.Name);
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
			if (const auto& structDependencyEntry = Registry.FixedTypes.Find(variantAlternativeEntry.Value.DataType); structDependencyEntry)
			{
				deps.Add(structDependencyEntry->Name);
			}
			else if (const auto& arrayDependencyEntry = Registry.ArrayTypes.Find(variantAlternativeEntry.Value.DataType); arrayDependencyEntry)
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
			else if (const auto& variantDependencyEntry = Registry.VariantTypes.Find(variantAlternativeEntry.Value.DataType); variantDependencyEntry)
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

	FString enumBody, structBody, allSources;

	FString outputDir = CreateDefaultOutputDirectory();
	if (outputDir.IsEmpty())
	{
		UE_LOG(LogHLACodeGen, Warning, TEXT("Failed to create default output directory for generated files at the GRILL DIS plugin's '\\Source\\DISRuntime\\Generated' folder. FOM Data type generation failed."));
		return;
	}

	//Enums - no ordering dependency
	for (auto& Enum : Registry.EnumTypes)
	{
		enumBody += EmitEnum(Enum.Value);
	}

	WriteFile(outputDir, TEXT("HLAGen_Enums.h"), EmitFileHeader({ TEXT("CoreMinimal.h"), TEXT("HLAGen_Enums.generated.h") }) + enumBody);

	//Structs, Arrays, and Variants - topologically sorted
	TArray<FString> sortedDataTypeNames = TopologicalSortDataTypes(Registry);
	for (auto& dataTypeName : sortedDataTypeNames)
	{
		FString name = TCHAR_TO_UTF8(*dataTypeName);
		if (const auto& structEntry = Registry.FixedTypes.Find(name); structEntry)
		{
			structBody += EmitStruct(Registry, *structEntry);
		}
		else if (const auto& arrayEntry = Registry.ArrayTypes.Find(name); arrayEntry)
		{
			structBody += EmitArray(Registry, *arrayEntry);
		}
		else if (const auto& variantEntry = Registry.VariantTypes.Find(name); variantEntry)
		{
			structBody += EmitVariant(Registry, *variantEntry);
		}
	}

	WriteFile(outputDir, TEXT("HLAGen_Structs.h"), EmitFileHeader({ TEXT("CoreMinimal.h"), TEXT("HLAGen_Enums.h"), TEXT("HLA/HLAValue.h"), TEXT("HLAGen_Structs.generated.h") }) + structBody);

	//Object classes - one file per class
	for (auto& objectEntry : Registry.Objects)
	{
		//Only create the object classes that are whitelisted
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
		//Only create the interaction classes that are whitelisted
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
	static const TArray<TCHAR> Separators = {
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

	out += FString::Printf(TEXT("//HLA Array Record: %s\n"), *FString(ArrayType.Name));
	out += TEXT("USTRUCT(BlueprintType)\n");
	out += FString::Printf(TEXT("struct FHLA_%s\n{\n"), *SanitizePascal(ArrayType.Name));
	out += TEXT("    GENERATED_BODY()\n\n");
	out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");

	FString variableType = ResolveToCppDeclaration(Registry, ArrayType, false);

	FString varName = SanitizeIdentifier(ArrayType.DataType);
	out += FString::Printf(TEXT("    TArray<%s> %s{};\n"),
		*variableType,
		*varName);

	out += TEXT("    void operator= (UHLAValue* InValue)\n")
		TEXT("    {\n");

	out += ResolveStructFieldToOverloadAssignment(Registry, ArrayType, varName);
	out += TEXT("    }\n};\n\n");

	return out;
}

FString HLACodeGenerator::EmitStruct(const HLATypeRegistry& Registry, const HLAFixedType& FixedType) const
{
	FString out;

	out += FString::Printf(TEXT("//HLA Fixed Record: %s\n"), *FString(FixedType.Name));
	out += TEXT("USTRUCT(BlueprintType)\n");
	out += FString::Printf(TEXT("struct FHLA_%s\n{\n"), *SanitizePascal(FixedType.Name));
	out += TEXT("    GENERATED_BODY()\n\n");

	FString operatorOverload = TEXT("    void operator= (UHLAValue* InValue)\n")
		TEXT("    {\n");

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

			operatorOverload += ResolveStructFieldToOverloadAssignment(Registry, structFieldBaseType, structFieldId);
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for Fixed Type %s in given FOM XML."), *structFieldEntry.DataType, *FixedType.Name);
		}
	}

	operatorOverload += TEXT("    }\n");

	out += operatorOverload + TEXT("};\n\n");
	return out;
}

FString HLACodeGenerator::EmitVariant(const HLATypeRegistry& Registry, const HLAVariantType& Variant) const
{
	FString out;
	FString name(Variant.Name);
	FString discriminantName(Variant.DiscriminantDataType);

	out += FString::Printf(TEXT("//HLA Variant Record: %s\n"), *name);
	out += TEXT("USTRUCT(BlueprintType)\n");
	out += FString::Printf(TEXT("struct FHLA_%s\n{\n    GENERATED_BODY()\n\n"),
		*SanitizePascal(name));

	FString operatorOverload = TEXT("    void operator= (UHLAValue* InValue)\n")
		TEXT("    {\n");

	FString sanitizedEnumName = SanitizePascal(discriminantName);

	//Discriminant - always typed
	out += TEXT("    //Discriminant - check this before reading alternatives\n");
	out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");
	out += FString::Printf(TEXT("    EHLA_%s %s_Discriminant{};\n\n"),
		*sanitizedEnumName,
		*SanitizeIdentifier(name));

	//Flat strategy - all alternatives present as named fields
	for (auto& Alt : Variant.Alternatives)
	{
		try
		{
			const HLABaseType& alternativeBaseType = Registry.FindDataType(Alt.Value.DataType);
			FString altCpp = ResolveToCppDeclaration(Registry, alternativeBaseType);
			FString altId = SanitizeIdentifier(Alt.Value.Name);

			out += FString::Printf(
				TEXT("    //Active when %s == EHLA_%s::%s\n"),
				*SanitizeIdentifier(discriminantName),
				*sanitizedEnumName,
				*SanitizeIdentifier(Alt.Key));
			out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");
			out += FString::Printf(TEXT("    %s %s{};\n\n"),
				*altCpp,
				*altId);

			operatorOverload += ResolveStructFieldToOverloadAssignment(Registry, alternativeBaseType, altId);
		}
		catch (std::runtime_error ex)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for Variant Type %s in given FOM XML."), *Alt.Value.DataType, *Variant.Name);
		}
	}

	operatorOverload += TEXT("    }\n");

	out += operatorOverload + TEXT("};\n\n");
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

	OutHeader += TEXT("    virtual void PostDecode() override;\n};\n");

	//Source file header
	OutSource += EmitFileHeader({ FString::Printf(TEXT("%s.h"), *generatedClassName), TEXT("HLA/HLAValue.h"), FString::Printf(TEXT("HLA/%s.h"), *FactoryClassName) });

	//PostDecode implementation
	OutSource += FString::Printf(TEXT("void U%s::PostDecode()\n{\n"), *generatedClassName);
	for (auto& entry : FieldData)
	{
		EmitPostDecodeField(Registry, OutSource, AccessorFunctionName, entry.Key, entry.Value.DataType);
	}
	OutSource += TEXT("}\n\n");
	//Auto-registration block
	OutSource += FString::Printf(
		TEXT("namespace\n{\n")
		TEXT("    struct FAutoRegister_%s\n    {\n")
		TEXT("        FAutoRegister_%s()\n        {\n")
		TEXT("            U%s::EnqueueRegistration(\n")
		TEXT("                TEXT(\"%s\"),\n")
		TEXT("                U%s::StaticClass());\n")
		TEXT("        }\n    };\n")
		TEXT("    static FAutoRegister_%s GAutoRegister_%s;\n}\n"),
		*pascalName, *pascalName, *FactoryClassName, *FOMClassName, *generatedClassName, *pascalName, *pascalName);
}

void HLACodeGenerator::EmitPostDecodeField(const HLATypeRegistry& Registry, FString& Out, const FString& AccessorFunctionName, const FString& FieldName, const FString& FieldDataType) const
{
	FString safeField = SanitizeIdentifier(FieldName);
	try
	{
		const HLABaseType& attributeBaseType = Registry.FindDataType(FieldDataType);

		Out += FString::Printf(TEXT("    if (UHLAValue* Val = ")
			TEXT("%s(TEXT(\"%s\")))\n"), *AccessorFunctionName, *FieldName);
		switch (attributeBaseType.GetKind())
		{
		case HLATypeKind::BASIC:
			Out += FString::Printf(TEXT("        %s = Val%s;\n\n"),
				*safeField, *HLABasicTypeToAccessor(static_cast<const HLABasicType&>(attributeBaseType)));
			break;
		case HLATypeKind::SIMPLE:
			Out += FString::Printf(TEXT("        %s = Val%s;\n\n"),
				*safeField, *HLABasicTypeToAccessor(static_cast<const HLASimpleType&>(attributeBaseType).Representation));
			break;
		case HLATypeKind::ENUM:
		{
			HLAEnumType enumType = static_cast<const HLAEnumType&>(attributeBaseType);

			//Enum representations over uint8 are not supported within Unreal Engine blueprints. Just represent as int32 in this case
			Out += (enumType.Representation.BitSize > 8) ?
				FString::Printf(TEXT("        %s = Val->AsInt32();\n\n"), *safeField) :
				FString::Printf(TEXT("        %s = static_cast<%s>(Val->AsInt32());\n\n"),
					*safeField, *ResolveToCppDeclaration(Registry, attributeBaseType));
			break;
		}
		case HLATypeKind::ARRAY:
		{
			FString arrayDataType = static_cast<const HLAArrayType&>(attributeBaseType).DataType;

			try
			{
				const HLABaseType& attributeArrayType = Registry.FindDataType(arrayDataType);

				Out += TEXT("    {\n");

				FString accessor = ResolveAccessor(attributeArrayType);
				FString cppType = ResolveToCppDeclaration(Registry, attributeBaseType, false);
				Out += FString::Printf(TEXT("        %s.Empty();\n"), *safeField);
				Out += FString::Printf(TEXT("        for (auto& arrayEntry : Val->ArrayElements)\n"), *safeField);

				if (accessor.IsEmpty())
				{
					Out += TEXT("        {\n");
					Out += FString::Printf(TEXT("            %s& itemToAdd = %s.AddDefaulted_GetRef();\n"), *cppType, *safeField);
					Out += FString::Printf(TEXT("            itemToAdd = arrayEntry;\n"), *safeField, *accessor);
					Out += TEXT("        }\n");
				}
				else
				{
					Out += (attributeArrayType.GetKind() == HLATypeKind::ENUM) ?
						FString::Printf(TEXT("            %s.Add(static_cast<%s>(arrayEntry%s));\n\n"), *safeField, *cppType, *accessor) :
						FString::Printf(TEXT("            %s.Add(arrayEntry%s);\n\n"), *safeField, *accessor);
				}

				Out += TEXT("    }\n\n");
			}
			catch (std::runtime_error ex)
			{
				UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayDataType, *FieldName);
			}
			break;
		}
		case HLATypeKind::FIXED_RECORD:
			Out += FString::Printf(TEXT("        %s = Val;\n\n"), *safeField);
			break;
		case HLATypeKind::VARIANT_RECORD:
			//TODO: Look into decoding variant based on discriminant
			//Discriminant-driven decode - emit a TODO comment and leave it for the user to implement if they want typed access
			Out += FString::Printf(
				TEXT("        {\n")
				TEXT("            //TODO: decode variant %s by discriminant\n")
				TEXT("            //%s = Val;\n")
				TEXT("        }\n\n"),
				*FieldName, *safeField, *SanitizePascal(FieldName));
			break;
		}
	}
	catch (std::runtime_error ex)
	{
		UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the field %s."), *FieldDataType, *FieldName);
	}
}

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
