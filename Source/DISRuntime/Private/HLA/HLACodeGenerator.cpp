// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLACodeGenerator.h"

//Project headers
#include "HLA/HLATypeRegistry.h"
#include "DISPluginSettings.h"

//Unreal Engine headers
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/PlatformFileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Internationalization/Regex.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

//Standard library headers
#include <stdexcept>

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
{}

HLACodeGenerator::~HLACodeGenerator()
{}

FString HLACodeGenerator::CreateDefaultOutputDirectory() const
{
	//Get the location of the GRILL DIS Plugin folder
	TSharedPtr<IPlugin> GrillDIS = IPluginManager::Get().FindPlugin("GRILLDISForUnreal");
	FString OutputDir;

	if (GrillDIS)
	{
		OutputDir = FPaths::ConvertRelativePathToFull(GrillDIS->GetBaseDir().Append("\\Source\\DISRuntime\\Generated"));

		//Ensure output directory exists before writing anything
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

void HLACodeGenerator::CleanseGeneratedFiles(FString FilePathToRemoveFrom) const
{
	//Only delete files we generated based on their name and extensions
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
	PlatformFile.IterateDirectory(*FilePathToRemoveFrom, [&](const TCHAR* FilenameOrDirectory, bool bIsDirectory) -> bool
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
			bool bManagedPrefix = ManagedPrefixes.ContainsByPredicate([&](const FString& Prefix)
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

FString HLACodeGenerator::HLABasicTypeToSetter(const HLABasicType& BasicType) const
{
	switch (BasicType.Semantic)
	{
	case HLASemantic::BOOL:
		return "->SetFromBool";
	case HLASemantic::CHAR:
		return "->SetFromString";
	case HLASemantic::WCHAR:
		return "->SetFromString";
	default:
		switch (BasicType.PrimitiveType)
		{
		case HLAPrimitiveType::FLOAT:
			return "->SetFromDouble";
		case HLAPrimitiveType::DOUBLE:
			return "->SetFromDouble";
		case HLAPrimitiveType::INT8:
		case HLAPrimitiveType::INT16:
		case HLAPrimitiveType::INT32:
			return "->SetFromInt64";
		case HLAPrimitiveType::INT64:
			return "->SetFromInt64";
		case HLAPrimitiveType::UINT8:
			return "->SetFromUInt64";
		case HLAPrimitiveType::UINT16:
			return "->SetFromUInt64";
		case HLAPrimitiveType::UINT32:
			return "->SetFromUInt64";
		case HLAPrimitiveType::UINT64:
			return "->SetFromUInt64";
		default:
			return "->SetFromDouble";
		}
	}
}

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
		FString arrayElementDataType = static_cast<const HLAArrayType&>(BaseType).DataType;
		bool isFString = false;

		try
		{
			//If the Array Type's data type is an array, fixed record, or variant record, then it is represented by another generated struct
			const HLABaseType& arrayDataBaseType = Registry.FindDataType(arrayElementDataType);
			if (arrayDataBaseType.GetKind() == HLATypeKind::ARRAY ||
				arrayDataBaseType.GetKind() == HLATypeKind::FIXED_RECORD ||
				arrayDataBaseType.GetKind() == HLATypeKind::VARIANT_RECORD)
			{
				return FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(BaseType.Name));
			}
			else
			{
				elemType = *ResolveToCppDeclaration(Registry, arrayDataBaseType);
				if (arrayDataBaseType.GetKind() == HLATypeKind::SIMPLE)
				{
					const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(arrayDataBaseType);
					isFString = simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR;
				}
			}
		}
		catch (const std::runtime_error&)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayElementDataType, *BaseType.Name);
		}

		return (IfArrayAppendTArray && !isFString) ? FString::Printf(TEXT("TArray<%s>"), *elemType) : elemType;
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

FString HLACodeGenerator::ResolveArrayToOverloadAssignment(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType, const HLABaseType& ArrayElementType, const FString& ArrayElementCppType,
	const FString& VariableName, bool IsStructField) const
{
	FString operatorOverload;

	//Strings are stored in Array Types, but stored as FStrings in C++
	bool isFString = false;
	if (ArrayElementType.GetKind() == HLATypeKind::SIMPLE)
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(ArrayElementType);
		isFString = simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR;
	}

	if (isFString)
	{
		if (IsStructField)
		{
			operatorOverload += FString::Printf(TEXT("        if (auto* mapValue = InValue->StructFields.Find(\"%s\"); mapValue && *mapValue)\n"), *VariableName);
			operatorOverload += TEXT("        {\n");
			operatorOverload += FString::Printf(TEXT("            %s = (*mapValue)->AsString();\n"), *VariableName);
			operatorOverload += TEXT("        }\n");
		}
		else
		{
			operatorOverload += FString::Printf(TEXT("        %s = InValue->AsString();\n"), *VariableName);
		}
	}
	else
	{
		operatorOverload += FString::Printf(TEXT("        %s.Empty();\n"), *VariableName);

		//No need to copy array if it is a fixed cardinality of 0
		if (ArrayType.IsVariableArray || ArrayType.FixedArrayCardinality > 0)
		{
			if (IsStructField)
			{
				operatorOverload += FString::Printf(TEXT("        if (auto* mapValue = InValue->StructFields.Find(\"%s\"); mapValue && *mapValue)\n"), *VariableName);
				operatorOverload += TEXT("        {\n");

				operatorOverload += FString::Printf(TEXT("            for (auto& arrayEntry : (*mapValue)->ArrayElements)\n"));
			}
			else
			{
				operatorOverload += FString::Printf(TEXT("        for (auto& arrayEntry : InValue->ArrayElements)\n"));
			}

			FString BlockIndent = IsStructField ? TEXT("            ") : TEXT("        ");
			FString BodyIndent = IsStructField ? TEXT("                ") : TEXT("            ");

			FString accessor;
			switch (ArrayElementType.GetKind())
			{
			case HLATypeKind::BASIC:
				accessor = *HLABasicTypeToAccessor(static_cast<const HLABasicType&>(ArrayElementType));
				break;
			case HLATypeKind::SIMPLE:
				accessor = *HLABasicTypeToAccessor(static_cast<const HLASimpleType&>(ArrayElementType).Representation);
				break;
			case HLATypeKind::ENUM:
				accessor = TEXT("->AsEnumValue()");
				break;
			}

			//If the accessor is empty, then the array's data is a complex type
			if (accessor.IsEmpty())
			{
				operatorOverload += BlockIndent + TEXT("{\n");
				operatorOverload += BodyIndent + FString::Printf(TEXT("%s& itemToAdd = %s.AddDefaulted_GetRef();\n"), *ArrayElementCppType, *VariableName);
				operatorOverload += BodyIndent + TEXT("if (arrayEntry)\n");
				operatorOverload += BodyIndent + TEXT("{\n");
				operatorOverload += BodyIndent + TEXT("    itemToAdd = arrayEntry;\n");
				operatorOverload += BodyIndent + TEXT("}\n");
				operatorOverload += BlockIndent + TEXT("}\n");
			}
			else
			{
				operatorOverload += (ArrayElementType.GetKind() == HLATypeKind::ENUM)
					? BodyIndent + FString::Printf(TEXT("%s.Add(static_cast<%s>(arrayEntry%s));\n\n"), *VariableName, *ArrayElementCppType, *accessor)
					: BodyIndent + FString::Printf(TEXT("%s.Add(arrayEntry%s);\n\n"), *VariableName, *accessor);
			}

			if (IsStructField)
			{
				operatorOverload += TEXT("        }\n");
			}
		}
	}

	return operatorOverload;
}

FString HLACodeGenerator::ResolveStructFieldToOverloadAssignment(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableCppType, const FString& VariableName) const
{
	FString operatorOverload;

	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
		operatorOverload += FString::Printf(TEXT("        if (auto* mapValue = InValue->StructFields.Find(\"%s\"); mapValue && *mapValue)\n"), *VariableName);
		operatorOverload += TEXT("        {\n");
		operatorOverload += FString::Printf(TEXT("            %s = (*mapValue)%s;\n"), *VariableName, *HLABasicTypeToAccessor(static_cast<const HLABasicType&>(BaseType)));
		operatorOverload += TEXT("        }\n");
		break;
	case HLATypeKind::SIMPLE:
		operatorOverload += FString::Printf(TEXT("        if (auto* mapValue = InValue->StructFields.Find(\"%s\"); mapValue && *mapValue)\n"), *VariableName);
		operatorOverload += TEXT("        {\n");
		operatorOverload += FString::Printf(TEXT("            %s = (*mapValue)%s;\n"), *VariableName, *HLABasicTypeToAccessor(static_cast<const HLASimpleType&>(BaseType).Representation));
		operatorOverload += TEXT("        }\n");
		break;
	case HLATypeKind::ENUM:
	{
		HLAEnumType enumType = static_cast<const HLAEnumType&>(BaseType);

		//Enum representations over uint8 are not supported within Unreal Engine blueprints. Just represent as int32 in this case
		operatorOverload += FString::Printf(TEXT("        if (auto* mapValue = InValue->StructFields.Find(\"%s\"); mapValue && *mapValue)\n"), *VariableName);
		operatorOverload += TEXT("        {\n");
		operatorOverload += (enumType.Representation.BitSize > 8) ?
			FString::Printf(TEXT("            %s = (*mapValue)->AsEnumValue();\n"), *VariableName) :
			FString::Printf(TEXT("            %s = static_cast<%s>((*mapValue)->AsEnumValue());\n"), *VariableName, *VariableCppType);
		operatorOverload += TEXT("        }\n");


		break;
	}
	case HLATypeKind::ARRAY:
	{
		const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(BaseType);

		try
		{
			//If the Array Type's data type is an array, fixed record, or variant record, then it is represented by another generated struct
			const HLABaseType& arrayElementType = Registry.FindDataType(arrayType.DataType);
			if (arrayElementType.GetKind() == HLATypeKind::ARRAY ||
				arrayElementType.GetKind() == HLATypeKind::FIXED_RECORD ||
				arrayElementType.GetKind() == HLATypeKind::VARIANT_RECORD)
			{
				operatorOverload += FString::Printf(TEXT("        if (auto* mapValue = InValue->StructFields.Find(\"%s\"); mapValue && *mapValue)\n"), *VariableName);
				operatorOverload += TEXT("        {\n");
				operatorOverload += FString::Printf(TEXT("            %s = *mapValue;\n"), *VariableName);
				operatorOverload += TEXT("        }\n");
			}
			else
			{
				FString arrayElementCppType = ResolveToCppDeclaration(Registry, arrayElementType, false);
				operatorOverload += ResolveArrayToOverloadAssignment(Registry, arrayType, arrayElementType, arrayElementCppType, VariableName, true);
			}
		}
		catch (const std::runtime_error&)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayType.DataType, *BaseType.Name);
		}
		break;
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		operatorOverload += FString::Printf(TEXT("        if (auto* mapValue = InValue->StructFields.Find(\"%s\"); mapValue && *mapValue)\n"), *VariableName);
		operatorOverload += TEXT("        {\n");
		operatorOverload += FString::Printf(TEXT("            %s = *mapValue;\n"), *VariableName);
		operatorOverload += TEXT("        }\n");
		break;
	}

	return operatorOverload;
}

FString HLACodeGenerator::ResolveArrayToHlaValue(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType, const HLABaseType& ArrayElementType, const FString& VariableName, bool IsStructField) const
{
	FString hlaValue;
	FString arrayName = TEXT("result");

	if (IsStructField)
	{
		arrayName = FString::Printf(TEXT("%s_ArrayValue"), *VariableName);
		hlaValue += FString::Printf(TEXT("        UHLAValue* %s = NewObject<UHLAValue>();\n"), *arrayName);
	}

	//Strings are stored in Array Types, but stored as FStrings in C++
	bool isFString = false;
	if (ArrayElementType.GetKind() == HLATypeKind::SIMPLE)
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(ArrayElementType);
		isFString = simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR;
	}

	if (isFString)
	{
		hlaValue += FString::Printf(TEXT("        %s->SetFromString(%s);\n"), *arrayName, *VariableName);
	}
	else if (ArrayType.IsVariableArray || ArrayType.FixedArrayCardinality > 0)
	{
		auto AppendArrayElement = [&](const FString& Setter, bool IsEnum = false)
			{
				hlaValue += TEXT("            UHLAValue* arrayValueEntry = NewObject<UHLAValue>();\n");
				hlaValue += (IsEnum)
					? TEXT("            arrayValueEntry->SetFromUInt64(static_cast<uint64>(arrayEntry));\n")
					: FString::Printf(TEXT("            arrayValueEntry%s(arrayEntry);\n"), *Setter);
				hlaValue += FString::Printf(TEXT("            %s->ArrayElements.Add(arrayValueEntry);\n"), *arrayName);
			};

		hlaValue += FString::Printf(TEXT("        for (auto& arrayEntry : %s)\n"), *VariableName);
		hlaValue += TEXT("        {\n");

		switch (ArrayElementType.GetKind())
		{
		case HLATypeKind::BASIC:
		{
			const HLABasicType& basicType = static_cast<const HLABasicType&>(ArrayElementType);
			AppendArrayElement(HLABasicTypeToSetter(basicType));
			break;
		}
		case HLATypeKind::SIMPLE:
		{
			const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(ArrayElementType);
			if (simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR)
			{
				hlaValue += FString::Printf(TEXT("        %s->SetFromString(%s);\n"), *arrayName, *VariableName);
			}
			else
			{
				AppendArrayElement(HLABasicTypeToSetter(simpleType.Representation));
			}
			break;
		}
		case HLATypeKind::ENUM:
			AppendArrayElement(TEXT(""), true);
			break;
		case HLATypeKind::ARRAY:
		case HLATypeKind::FIXED_RECORD:
		case HLATypeKind::VARIANT_RECORD:
			hlaValue += FString::Printf(TEXT("            %s->ArrayElements.Add(arrayEntry.ToHLAValue());\n"), *arrayName);

			break;
		}

		hlaValue += TEXT("        }\n");
	}

	if (IsStructField)
	{
		hlaValue += FString::Printf(TEXT("        result->StructFields.Add(TEXT(\"%s\"), %s);\n"), *VariableName, *arrayName);
	}

	return hlaValue;
}

FString HLACodeGenerator::ResolveStructFieldToHlaValue(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableName) const
{
	FString hlaValue;

	auto AppendBasicElement = [&](const FString& Setter, bool IsEnum = false)
		{
			FString newValueEntryName = FString::Printf(TEXT("%s_Value"), *VariableName);
			hlaValue += FString::Printf(TEXT("        UHLAValue* %s = NewObject<UHLAValue>();\n"), *newValueEntryName);
			hlaValue += (IsEnum)
				? FString::Printf(TEXT("        %s->SetFromUInt64(static_cast<uint64>(%s));\n"), *newValueEntryName, *VariableName)
				: FString::Printf(TEXT("        %s%s(%s);\n"), *newValueEntryName, *Setter, *VariableName);
			hlaValue += FString::Printf(TEXT("        result->StructFields.Add(TEXT(\"%s\"), %s);\n"), *VariableName, *newValueEntryName);
		};

	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
	{
		const HLABasicType& basicType = static_cast<const HLABasicType&>(BaseType);
		AppendBasicElement(HLABasicTypeToSetter(basicType));
		break;
	}
	case HLATypeKind::SIMPLE:
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(BaseType);
		AppendBasicElement(HLABasicTypeToSetter(simpleType.Representation));
		break;
	}
	case HLATypeKind::ENUM:
		AppendBasicElement(TEXT(""), true);
		break;
	case HLATypeKind::ARRAY:
	{
		const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(BaseType);

		try
		{
			//If the Array Type's data type is an array, fixed record, or variant record, then it is represented by another generated struct
			const HLABaseType& arrayElementType = Registry.FindDataType(arrayType.DataType);
			if (arrayElementType.GetKind() == HLATypeKind::ARRAY ||
				arrayElementType.GetKind() == HLATypeKind::FIXED_RECORD ||
				arrayElementType.GetKind() == HLATypeKind::VARIANT_RECORD)
			{
				hlaValue += FString::Printf(TEXT("        result->StructFields.Add(TEXT(\"%s\"), %s.ToHLAValue());\n"), *VariableName, *VariableName);
			}
			else
			{
				hlaValue += ResolveArrayToHlaValue(Registry, arrayType, arrayElementType, VariableName, true);
			}
		}
		catch (const std::runtime_error&)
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

FString HLACodeGenerator::ResolveEncodingClassName(const HLABaseType& BaseType) const
{
	FString className;

	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
	{
		if (!BaseType.DataElementClassName.IsEmpty())
		{
			className = BaseType.DataElementClassName;
		}
		else
		{
			className = FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(BaseType.Name));
		}

		break;
	}
	case HLATypeKind::SIMPLE:
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(BaseType);

		if (!simpleType.DataElementClassName.IsEmpty())
		{
			className = simpleType.DataElementClassName;
		}
		else
		{
			className = ResolveEncodingClassName(simpleType.Representation);
		}

		break;
	}
	case HLATypeKind::ENUM:
	{
		const HLAEnumType& enumType = static_cast<const HLAEnumType&>(BaseType);

		if (!enumType.DataElementClassName.IsEmpty())
		{
			className = enumType.DataElementClassName;
		}
		else
		{
			className = ResolveEncodingClassName(enumType.Representation);
		}

		break;
	}
	case HLATypeKind::ARRAY:
	{
		//Only handle predefined array types. There isn't a predefined class for FOM array types
		className = BaseType.DataElementClassName;
	}
	default:
		//There aren't predefined classes for fixed or variant records
		break;
	}

	return className;
}

FString HLACodeGenerator::ResolveArrayToRtiTypeEncode(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType, const HLABaseType& ArrayElementType, const FString& VariableName, const FString& EncodedFieldName) const
{
	FString rtiEncode;

	auto AppendStringArray = [&](HLASemantic SemanticType)
		{
			FString rtiStringType = (SemanticType == HLASemantic::WCHAR) ? TEXT("rti1516_2025::HLAunicodeString") : TEXT("rti1516_2025::HLAASCIIstring");
			FString stringType = (SemanticType == HLASemantic::WCHAR) ? TEXT("wstring") : TEXT("string");
			rtiEncode += FString::Printf(TEXT("        auto* %s_Encoded = Out.Make<%s>(std::%s(*%s));\n"), *VariableName, *rtiStringType, *stringType, *VariableName);
		};

	if (!ArrayType.DataElementClassName.IsEmpty())
	{
		//Strings are stored in Array Types, but stored as FStrings in C++
		bool IsString = false;
		HLASemantic semanticType = HLASemantic::NONE;
		if (ArrayElementType.GetKind() == HLATypeKind::SIMPLE)
		{
			const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(ArrayElementType);

			//If its an array of characters, it is stored as an FString. Verify it's not fixed cadinality and use appropriate HLA data elements
			semanticType = simpleType.Representation.Semantic;
			IsString = (!ArrayType.FixedArrayCardinality && (semanticType == HLASemantic::WCHAR || semanticType == HLASemantic::CHAR));
		}

		if (IsString)
		{
			AppendStringArray(semanticType);
		}
		else
		{
			//ArrayType is a predefined HLA type in the IEEE standard, hence a non-empty DataElementClassName. ArrayElementType should be predefined as well
			rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s>(reinterpret_cast<const %s*>(%s.GetData(), %s.Num()));\n"),
				*ArrayType.DataElementClassName, *ArrayType.Name, *ResolveEncodingClassName(ArrayElementType), *VariableName, *VariableName);
		}
	}
	else
	{
		FString elementTypeName = FString::Printf(TEXT("%s_ElementType"), *VariableName);
		FString elemType = FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(ArrayType.DataType));

		auto AppendArrayElementsBasic = [&](const FString& ClassName, const HLABasicType& Representation, bool IsOctetPair, bool IsEnumType = false)
			{
				FString arrayRtiType = (ArrayType.IsVariableArray) ? TEXT("rti1516_2025::HLAvariableArray") : TEXT("rti1516_2025::HLAfixedArray");
				FString arraySize = (ArrayType.IsVariableArray) ? TEXT("") : FString::Printf(TEXT(", %d"), ArrayType.FixedArrayCardinality);

				rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s> (*%s%s);\n"), *EncodedFieldName, *arrayRtiType, *elementTypeName, *arraySize);

				//Iterate through elements and append
				if (ArrayType.IsVariableArray)
				{
					rtiEncode += FString::Printf(TEXT("        for (int i = 0; i < %s.Num(); ++i)\n"), *VariableName);
				}
				else
				{
					rtiEncode += FString::Printf(TEXT("        int arraySize = (%s.Num() < %d) ? %s.Num() : %d;\n"), *VariableName, ArrayType.FixedArrayCardinality, *VariableName, ArrayType.FixedArrayCardinality);
					rtiEncode += FString::Printf(TEXT("        for (int i = 0; i < arraySize; ++i)\n"));
				}

				rtiEncode += TEXT("        {\n");

				FString arrayAccessor = FString::Printf(TEXT("%s[i]"), *VariableName);

				if (IsEnumType)
				{
					arrayAccessor = FString::Printf(TEXT("static_cast<%s>(%s[i])"), *HLABasicTypeToCppType(Representation), *VariableName);
				}
				else if (IsOctetPair)
				{
					rtiEncode += FString::Printf(TEXT("            uint16_t octetPairVal = static_cast<uint16_t>(%s);\n"), *arrayAccessor);
					if (Representation.BigEndian)
					{
						rtiEncode += TEXT("            rti1516_2025::OctetPair pair (\n")
							TEXT("                static_cast<rti1516_2025::Octet>((octetPairVal >> 8) & 0xFF),\n")
							TEXT("                static_cast<rti1516_2025::Octet>(octetPairVal & 0xFF));\n");
					}
					else
					{
						rtiEncode += TEXT("            rti1516_2025::OctetPair pair (\n")
							TEXT("                static_cast<rti1516_2025::Octet>(octetPairVal & 0xFF),\n")
							TEXT("                static_cast<rti1516_2025::Octet>((octetPairVal >> 8) & 0xFF));\n");
					}

					arrayAccessor = TEXT("pair");
				}

				if (ArrayType.IsVariableArray)
				{
					rtiEncode += FString::Printf(TEXT("            auto* entryEnc = Out.Make<%s>(%s);\n"), *ClassName, *arrayAccessor);
					rtiEncode += FString::Printf(TEXT("            %s->addElementPointer(entryEnc);\n"), *EncodedFieldName);

				}
				else
				{
					rtiEncode += FString::Printf(TEXT("            %s entryEnc(%s);\n"), *ClassName, *arrayAccessor);
					rtiEncode += FString::Printf(TEXT("            %s->set(i, entryEnc);\n"), *EncodedFieldName);
				}

				rtiEncode += TEXT("        }\n");
			};

		switch (ArrayElementType.GetKind())
		{
		case HLATypeKind::BASIC:
		{
			const HLABasicType& basicType = static_cast<const HLABasicType&>(ArrayElementType);

			rtiEncode += ResolveStructFieldToRtiTypeEncode(Registry, ArrayElementType, elementTypeName, false, elementTypeName);

			bool isOctetPair = (basicType.PrimitiveType == HLAPrimitiveType::UINT16 && basicType.Semantic == HLASemantic::OCTET);

			AppendArrayElementsBasic(ResolveEncodingClassName(basicType), basicType, isOctetPair);
			break;
		}
		case HLATypeKind::SIMPLE:
		{
			const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(ArrayElementType);

			//If its an array of characters, it is stored as an FString. Verify it's not fixed cadinality and use appropriate HLA data elements
			if (!ArrayType.FixedArrayCardinality && (simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR))
			{
				AppendStringArray(simpleType.Representation.Semantic);
			}
			else
			{
				rtiEncode += ResolveStructFieldToRtiTypeEncode(Registry, ArrayElementType, elementTypeName, false, elementTypeName);

				bool isOctetPair = (simpleType.Representation.PrimitiveType == HLAPrimitiveType::UINT16 && simpleType.Representation.Semantic == HLASemantic::OCTET);

				AppendArrayElementsBasic(ResolveEncodingClassName(simpleType), simpleType.Representation, isOctetPair);
			}
			break;
		}
		case HLATypeKind::ENUM:
		{
			const HLAEnumType& enumType = static_cast<const HLAEnumType&>(ArrayElementType);

			rtiEncode += ResolveStructFieldToRtiTypeEncode(Registry, ArrayElementType, elementTypeName, false, elementTypeName);

			AppendArrayElementsBasic(ResolveEncodingClassName(enumType), enumType.Representation, false, true);
			break;
		}
		case HLATypeKind::ARRAY:
		case HLATypeKind::FIXED_RECORD:
		case HLATypeKind::VARIANT_RECORD:
			rtiEncode += FString::Printf(TEXT("        FHLAEncodedElement %s = %s::MakeDefault();\n"), *elementTypeName, *elemType);

			FString arrayRtiType = (ArrayType.IsVariableArray) ? TEXT("rti1516_2025::HLAvariableArray") : TEXT("rti1516_2025::HLAfixedArray");
			FString arraySize = (ArrayType.IsVariableArray) ? TEXT("") : FString::Printf(TEXT(", %d"), ArrayType.FixedArrayCardinality);

			rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s> (*%s.Root%s);\n"), *EncodedFieldName, *arrayRtiType, *elementTypeName, *arraySize);
			rtiEncode += FString::Printf(TEXT("        Out.Adopt(std::move(%s));\n"), *elementTypeName);

			//Iterate through elements and append
			rtiEncode += FString::Printf(TEXT("        for (int i = 0; i < %s.Num(); ++i)\n"), *VariableName);
			rtiEncode += TEXT("        {\n");
			rtiEncode += FString::Printf(TEXT("            FHLAEncodedElement entryEnc = %s[i].FormEncodedElement();\n"), *VariableName);
			rtiEncode += (ArrayType.IsVariableArray)
				? FString::Printf(TEXT("            %s->addElementPointer(entryEnc.Root);\n"), *EncodedFieldName)
				: FString::Printf(TEXT("            %s->set(i, *entryEnc.Root);\n"), *EncodedFieldName);
			rtiEncode += TEXT("            Out.Adopt(std::move(entryEnc));\n");
			rtiEncode += TEXT("        }\n");

			break;
		}
	}

	return rtiEncode;
}

FString HLACodeGenerator::ResolveStructFieldToRtiTypeEncode(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableName, bool InitializeRtiType, FString& EncodedFieldName) const
{
	FString rtiEncode;
	EncodedFieldName = FString::Printf(TEXT("%s_Encoded"), *VariableName);

	auto AppendBasicRtiDeclaration = [&](const FString& ClassName, bool IsOctetPair, bool IsBigEndian, const FString& VariableDeclaration)
		{
			if (InitializeRtiType)
			{
				if (IsOctetPair)
				{
					rtiEncode += FString::Printf(TEXT("        uint16_t octetPairVal = static_cast<uint16_t>(%s);\n"), *VariableName);
					if (IsBigEndian)
					{
						rtiEncode += TEXT("            rti1516_2025::OctetPair pair (\n")
							TEXT("                static_cast<rti1516_2025::Octet>((octetPairVal >> 8) & 0xFF),\n")
							TEXT("                static_cast<rti1516_2025::Octet>(octetPairVal & 0xFF));\n");
					}
					else
					{
						rtiEncode += TEXT("            rti1516_2025::OctetPair pair (\n")
							TEXT("                static_cast<rti1516_2025::Octet>(octetPairVal & 0xFF),\n")
							TEXT("                static_cast<rti1516_2025::Octet>((octetPairVal >> 8) & 0xFF));\n");
					}

					rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s>(pair);\n"), *EncodedFieldName, *ClassName);
				}
				else
				{
					rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s>(%s);\n"), *EncodedFieldName, *ClassName, *VariableDeclaration);
				}
			}
			else
			{
				rtiEncode += FString::Printf(TEXT("        auto* %s = Out.Make<%s>();\n"), *EncodedFieldName, *ClassName);
			}
		};

	switch (BaseType.GetKind())
	{
	case HLATypeKind::BASIC:
	{
		const HLABasicType& basicType = static_cast<const HLABasicType&>(BaseType);

		bool isOctetPair = (basicType.PrimitiveType == HLAPrimitiveType::UINT16 && basicType.Semantic == HLASemantic::OCTET);

		AppendBasicRtiDeclaration(ResolveEncodingClassName(basicType), isOctetPair, basicType.BigEndian, VariableName);
		break;
	}
	case HLATypeKind::SIMPLE:
	{
		const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(BaseType);

		bool isOctetPair = (simpleType.Representation.PrimitiveType == HLAPrimitiveType::UINT16 && simpleType.Representation.Semantic == HLASemantic::OCTET);

		AppendBasicRtiDeclaration(ResolveEncodingClassName(simpleType), isOctetPair, simpleType.Representation.BigEndian, VariableName);

		break;
	}
	case HLATypeKind::ENUM:
	{
		const HLAEnumType& enumType = static_cast<const HLAEnumType&>(BaseType);

		FString varDeclaration = FString::Printf(TEXT("static_cast<%s>(%s)"), *HLABasicTypeToCppType(enumType.Representation), *VariableName);

		AppendBasicRtiDeclaration(ResolveEncodingClassName(enumType), false, enumType.Representation.BigEndian, varDeclaration);
		break;
	}
	case HLATypeKind::ARRAY:
	{
		const HLAArrayType& arrayType = static_cast<const HLAArrayType&>(BaseType);

		try
		{
			const HLABaseType& arrayElementType = Registry.FindDataType(arrayType.DataType);

			//If the Array Type's data type is an array, fixed record, or variant record, then it is represented by another generated struct
			if (arrayElementType.GetKind() == HLATypeKind::ARRAY ||
				arrayElementType.GetKind() == HLATypeKind::FIXED_RECORD ||
				arrayElementType.GetKind() == HLATypeKind::VARIANT_RECORD)
			{
				rtiEncode += FString::Printf(TEXT("        FHLAEncodedElement %s = %s.FormEncodedElement();\n"), *EncodedFieldName, *VariableName);
			}
			else
			{
				rtiEncode += ResolveArrayToRtiTypeEncode(Registry, arrayType, arrayElementType, VariableName, EncodedFieldName);
			}
		}
		catch (const std::runtime_error&)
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

FString HLACodeGenerator::ResolveStructAutoRegister(const FString& StructName) const
{
	//Auto-registration block -- Registers the struct on startup by adding it to the struct factory for later lookup
	FString autoRegister = TEXT("namespace\n")
		TEXT("{\n");

	autoRegister += FString::Printf(TEXT("    void AssignFromValue_%s(void* Ptr, const UHLAValue* Value)\n"), *StructName);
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

	autoRegister += FString::Printf(TEXT("    rti1516_2025::VariableLengthData Encode_%s(const void* Ptr)\n"), *StructName);
	autoRegister += TEXT("    {\n");
	autoRegister += FString::Printf(TEXT("        return static_cast<const FHLA_%s*>(Ptr)->Encode();\n"), *StructName);
	autoRegister += TEXT("    }\n\n");

	autoRegister += FString::Printf(TEXT("    struct FAutoRegisterStruct_%s\n"), *StructName);
	autoRegister += TEXT("    {\n");
	autoRegister += FString::Printf(TEXT("        FAutoRegisterStruct_%s()\n"), *StructName);
	autoRegister += TEXT("        {\n")
		TEXT("            FHLAStructTypeInfo Info\n")
		TEXT("            {\n");
	//References to the functions to avoid calling them before the engine is ready
	autoRegister += FString::Printf(TEXT("                &FHLA_%s::StaticStruct,\n"), *StructName);
	autoRegister += FString::Printf(TEXT("                &AssignFromValue_%s,\n"), *StructName);
	autoRegister += FString::Printf(TEXT("                &ToHLAValue_%s,\n"), *StructName);
	autoRegister += FString::Printf(TEXT("                &FormEncodedElement_%s,\n"), *StructName);
	autoRegister += FString::Printf(TEXT("                &Encode_%s\n"), *StructName);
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
		for (auto& structFieldEntry : structEntry.Value->Fields)
		{
			//Struct, array, variant dependencies affect ordering
			if (const auto* structDependencyEntry = Registry.FixedTypes.Find(structFieldEntry.DataType))
			{
				deps.Add(structDependencyEntry->Get()->Name);
			}
			else if (const auto* arrayDependencyEntry = Registry.ArrayTypes.Find(structFieldEntry.DataType))
			{
				try
				{
					const HLABaseType& dataTypeBaseType = Registry.FindDataType(arrayDependencyEntry->Get()->DataType);
					switch (dataTypeBaseType.GetKind())
					{
					case HLATypeKind::ARRAY:
					case HLATypeKind::VARIANT_RECORD:
					case HLATypeKind::FIXED_RECORD:
						deps.Add(arrayDependencyEntry->Get()->Name);
						break;
					default:
						continue;
					}
				}
				catch (const std::runtime_error&)
				{
					UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the array %s in Fixed Record %s."), *arrayDependencyEntry->Get()->DataType, *arrayDependencyEntry->Get()->Name, *structEntry.Key);
				}
			}
			else if (const auto* variantDependencyEntry = Registry.VariantTypes.Find(structFieldEntry.DataType))
			{
				deps.Add(variantDependencyEntry->Get()->Name);
			}
		}
		dependencies.Add(structEntry.Key, deps);
	}

	for (auto& arrayEntry : Registry.ArrayTypes)
	{
		TSet<FString> deps;
		//Only need array entries for arrays of arrays, fixed records, and variant records
		if (const auto* arrayDependencyEntry = Registry.ArrayTypes.Find(arrayEntry.Value->DataType))
		{
			deps.Add(arrayDependencyEntry->Get()->Name);
			dependencies.Add(arrayEntry.Key, deps);
		}
		else if (const auto* fixedDependencyEntry = Registry.FixedTypes.Find(arrayEntry.Value->DataType))
		{
			deps.Add(fixedDependencyEntry->Get()->Name);
			dependencies.Add(arrayEntry.Key, deps);
		}
		else if (const auto* variantDependencyEntry = Registry.VariantTypes.Find(arrayEntry.Value->DataType))
		{
			deps.Add(variantDependencyEntry->Get()->Name);
			dependencies.Add(arrayEntry.Key, deps);
		}
	}

	for (auto& variantEntry : Registry.VariantTypes)
	{
		TSet<FString> deps;
		for (auto& variantAlternativeEntry : variantEntry.Value->Alternatives)
		{
			//Struct, array, variant dependencies affect ordering
			if (const auto* structDependencyEntry = Registry.FixedTypes.Find(variantAlternativeEntry.DataType))
			{
				deps.Add(structDependencyEntry->Get()->Name);
			}
			else if (const auto* arrayDependencyEntry = Registry.ArrayTypes.Find(variantAlternativeEntry.DataType))
			{
				try
				{
					const HLABaseType& dataTypeBaseType = Registry.FindDataType(arrayDependencyEntry->Get()->DataType);
					switch (dataTypeBaseType.GetKind())
					{
					case HLATypeKind::ARRAY:
					case HLATypeKind::VARIANT_RECORD:
					case HLATypeKind::FIXED_RECORD:
						deps.Add(dataTypeBaseType.Name);
						break;
					default:
						continue;
					}
				}
				catch (const std::runtime_error&)
				{
					UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the array %s in Variant Record %s."), *arrayDependencyEntry->Get()->DataType,
						*arrayDependencyEntry->Get()->Name, *variantEntry.Key);
				}
			}
			else if (const auto* variantDependencyEntry = Registry.VariantTypes.Find(variantAlternativeEntry.DataType))
			{
				deps.Add(variantDependencyEntry->Get()->Name);
			}
		}
		dependencies.Add(variantEntry.Key, deps);
	}

	TArray<FString> sorted;
	TSet<FString> visited;

	//Visit all dependencies and create a sorted order
	for (auto& dependency : dependencies)
	{
		VisitDataType(dependency.Key, dependencies, visited, sorted);
	}

	return sorted;
}

void HLACodeGenerator::VisitDataType(const FString& Name, TMap<FString, TSet<FString>>& DataTypeDeps, TSet<FString>& Visited, TArray<FString>& Sorted) const
{
	//Make sure we haven't already visited this type to prevent infinite loops
	if (Visited.Contains(Name))
	{
		return;
	}

	Visited.Add(Name);

	//Visit each dependecy
	if (TSet<FString>* deps = DataTypeDeps.Find(Name))
	{
		for (auto& dep : *deps)
		{
			VisitDataType(dep, DataTypeDeps, Visited, Sorted);
		}
	}

	//Once all dependencies visited, add to end of array
	Sorted.Add(Name);
}

void HLACodeGenerator::GenerateFOMCode(const HLATypeRegistry& Registry, const TArray<FFilePath>& FOMFullFilePaths)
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
		if (Basic.Value->DataElementClassName.IsEmpty())
		{
			FString isBigEndian = (Basic.Value->BigEndian) ? TEXT("true") : TEXT("false");
			FString isSigned = (Basic.Value->IsSigned()) ? TEXT("true") : TEXT("false");
			basicBody += FString::Printf(TEXT("using FHLA_%s = THLACustomBasicData<%d, %s, %s>;\n"), *SanitizePascal(Basic.Value->Name), Basic.Value->GetByteSize(), *isBigEndian, *isSigned);
		}
	}

	WriteFile(outputDir, TEXT("HLAGen_BasicData.h"), EmitFileHeader({ TEXT("HLA/HLACustomBasicData.h") }) + basicBody);

	//Enums
	for (auto& Enum : Registry.EnumTypes)
	{
		enumBody += EmitEnum(*Enum.Value);
	}

	WriteFile(outputDir, TEXT("HLAGen_Enums.h"), EmitFileHeader({ TEXT("CoreMinimal.h"), TEXT("HLAGen_Enums.generated.h") }) + enumBody);

	//Arrays, Fixed Records, and Variant Records - topologically sorted. All added to same struct file.
	TArray<FString> sortedDataTypeNames = TopologicalSortDataTypes(Registry);
	for (auto& dataTypeName : sortedDataTypeNames)
	{
		if (const auto* structEntry = Registry.FixedTypes.Find(dataTypeName))
		{
			structBody += EmitStruct(Registry, *structEntry->Get());
		}
		else if (const auto* variantEntry = Registry.VariantTypes.Find(dataTypeName))
		{
			structBody += EmitVariant(Registry, *variantEntry->Get());
		}
		else if (const auto* arrayEntry = Registry.ArrayTypes.Find(dataTypeName))
		{
			structBody += EmitArray(Registry, *arrayEntry->Get());
		}
	}

	WriteFile(outputDir, TEXT("HLAGen_Structs.h"), EmitFileHeader({ TEXT("CoreMinimal.h"), TEXT("HLAGen_BasicData.h"), TEXT("HLAGen_Enums.h"), TEXT("HLA/HLAValue.h"),
		TEXT("HLA/HLAEncodedElement.h"), TEXT("HLA/HLAStructFactory.h"), TEXT("RTI/encoding/BasicDataElements.h"), TEXT("RTI/encoding/HLAfixedArray.h"), TEXT("RTI/encoding/HLAfixedRecord.h"),
		TEXT("RTI/encoding/HLAvariableArray.h"), TEXT("RTI/encoding/HLAvariantRecord.h"), TEXT("RTI/encoding/HLAextendableVariantRecord.h"), TEXT("RTI/time/HLAinteger64Time.h"), TEXT("RTI/time/HLAfloat64Time.h"),
		TEXT("RTI/encoding/HLAopaqueData.h"), TEXT("RTI/VariableLengthData.h"), TEXT("HLAGen_Structs.generated.h") }) + structBody);

	//Object classes
	for (auto& objectEntry : Registry.Objects)
	{
		FString header, source;

		FString className = EmitClass(Registry, objectEntry.Key, objectEntry.Value->ParentFullName, objectEntry.Value->DeclaredAttributes, false, header, source);

		WriteFile(outputDir, FString::Printf(TEXT("%s.h"), *className), header);
		WriteFile(outputDir, FString::Printf(TEXT("%s.cpp"), *className), source);
	}

	//Interaction Classes
	for (auto& interaction : Registry.Interactions)
	{
		FString header, source;

		FString className = EmitClass(Registry, interaction.Key, interaction.Value->ParentFullName, interaction.Value->DeclaredParameters, true, header, source);

		WriteFile(outputDir, FString::Printf(TEXT("%s.h"), *className), header);
		WriteFile(outputDir, FString::Printf(TEXT("%s.cpp"), *className), source);
	}

	//Write meta file for stale detection
	WriteMetaFile(Registry, outputDir, FOMFullFilePaths);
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

	//Append an underscore if sanitization resulted in a reserved keyword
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

FString HLACodeGenerator::EmitFileHeader(const TArray<FString>& Includes, bool IncludePragma) const
{
	FString Out;
	Out += TEXT("//Auto-generated by HLACodeGenerator - DO NOT EDIT\n\n");
	Out += TEXT("#pragma once\n\n");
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

	bool containsGeneratedDefault = false;

	//Make sure an enum 0 entry always exists. Avoids Unreal Engine warnings
	if (!EnumType.EnumEntries.Contains(0))
	{
		enumBody += FString::Printf(
			TEXT("    HLA_GeneratedDefault = 0 UMETA(Hidden), //AVOID USING. Added in by GRILL DIS HLACodeGenerator to avoid Unreal Engine compile warnings.\n"));

		containsGeneratedDefault = true;
	}

	bool isFirstEntry = true;

	for (auto& enumEntry : EnumType.EnumEntries)
	{
		if (isFirstEntry && containsGeneratedDefault)
		{
			enumBody += FString::Printf(
				TEXT("    %s = %d UMETA(CPP_Default),\n"), *SanitizeIdentifier(enumEntry.Value), enumEntry.Key);
			isFirstEntry = false;
		}
		else
		{
			enumBody += FString::Printf(
				TEXT("    %s = %d,\n"), *SanitizeIdentifier(enumEntry.Value), enumEntry.Key);
		}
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
		const HLABaseType& arrayElementType = Registry.FindDataType(ArrayType.DataType);

		out += FString::Printf(TEXT("//HLA Array Record: %s\n"), *FString(ArrayType.Name));
		out += TEXT("USTRUCT(BlueprintType)\n");
		out += FString::Printf(TEXT("struct %s\n{\n"), *cppArrayName);
		out += TEXT("    GENERATED_BODY()\n\n");
		out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");

		//If the Array Type's data type is an array, fixed record, or variant record, then it is represented by another generated struct
		FString variableType;
		if (arrayElementType.GetKind() == HLATypeKind::ARRAY ||
			arrayElementType.GetKind() == HLATypeKind::FIXED_RECORD ||
			arrayElementType.GetKind() == HLATypeKind::VARIANT_RECORD)
		{
			variableType = FString::Printf(TEXT("FHLA_%s"), *SanitizePascal(arrayElementType.Name));
		}
		else
		{
			variableType = ResolveToCppDeclaration(Registry, arrayElementType, false);
		}

		//Strings are stored in Array Types, but stored as FStrings in C++
		bool isFString = false;
		if (arrayElementType.GetKind() == HLATypeKind::SIMPLE)
		{
			const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(arrayElementType);
			isFString = simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR;
		}

		FString varName = SanitizeIdentifier(ArrayType.DataType);
		out += (isFString)
			? FString::Printf(TEXT("    %s %s{};\n\n"), *variableType, *varName)
			: FString::Printf(TEXT("    TArray<%s> %s{};\n\n"), *variableType, *varName);

		out += TEXT("    void operator= (const UHLAValue* InValue)\n")
			TEXT("    {\n")
			TEXT("        if (!InValue)\n")
			TEXT("        {\n")
			TEXT("            return;\n")
			TEXT("        }\n\n");

		out += ResolveArrayToOverloadAssignment(Registry, ArrayType, arrayElementType, variableType, varName, false);
		out += TEXT("    }\n\n");

		out += TEXT("    FHLAEncodedElement FormEncodedElement() const\n")
			TEXT("    {\n")
			TEXT("        FHLAEncodedElement Out;\n");

		FString encodedFieldName = FString::Printf(TEXT("%s_Encoded"), *varName);
		out += ResolveArrayToRtiTypeEncode(Registry, ArrayType, arrayElementType, varName, encodedFieldName);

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

		out += ResolveArrayToHlaValue(Registry, ArrayType, arrayElementType, varName, false);

		out += TEXT("        return result;\n")
			TEXT("    }\n\n")
			TEXT("    static FHLAEncodedElement MakeDefault()\n")
			TEXT("    {\n");
		out += FString::Printf(TEXT("        %s defaultValue;\n"), *cppArrayName);
		out += TEXT("        return defaultValue.FormEncodedElement();\n")
			TEXT("    }\n};\n\n");
		out += ResolveStructAutoRegister(sanitizedName);
	}
	catch (const std::runtime_error&)
	{
		UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for Array Type %s in given FOM XML."), *ArrayType.DataType, *ArrayType.Name);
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

	FString operatorOverload = TEXT("    void operator= (const UHLAValue* InValue)\n")
		TEXT("    {\n")
		TEXT("        if (!InValue)\n")
		TEXT("        {\n")
		TEXT("            return;\n")
		TEXT("        }\n\n");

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
					const HLABaseType& arrayElementType = Registry.FindDataType(arrayType.DataType);

					//If the Array Type's data type is an array, fixed record, or variant record, then it is represented by another generated struct
					if (arrayElementType.GetKind() == HLATypeKind::ARRAY ||
						arrayElementType.GetKind() == HLATypeKind::FIXED_RECORD ||
						arrayElementType.GetKind() == HLATypeKind::VARIANT_RECORD)
					{
						formEncodedElement += FString::Printf(TEXT("        encodedStruct->appendElementPointer(%s.Root);\n"), *encodedFieldName);
						formEncodedElement += FString::Printf(TEXT("        Out.Adopt(std::move(%s));\n"), *encodedFieldName);
					}
					else
					{
						formEncodedElement += FString::Printf(TEXT("        encodedStruct->appendElementPointer(%s);\n"), *encodedFieldName);
					}
				}
				catch (const std::runtime_error&)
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
		catch (const std::runtime_error&)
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
	FString sanitizedPascalName = SanitizePascal(Variant.Name);
	FString cppStructName = FString::Printf(TEXT("FHLA_%s"), *sanitizedPascalName);

	out += FString::Printf(TEXT("//HLA Variant Record: %s\n"), *Variant.Name);
	out += TEXT("USTRUCT(BlueprintType)\n");
	out += FString::Printf(TEXT("struct %s\n{\n    GENERATED_BODY()\n\n"), *cppStructName);

	FString operatorOverload = TEXT("    void operator= (const UHLAValue* InValue)\n")
		TEXT("    {\n")
		TEXT("        if (!InValue)\n")
		TEXT("        {\n")
		TEXT("            return;\n")
		TEXT("        }\n\n");

	FString formEncodedElement = TEXT("    FHLAEncodedElement FormEncodedElement() const\n")
		TEXT("    {\n")
		TEXT("        FHLAEncodedElement Out;\n");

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

	FString sanitizedEnumName = SanitizePascal(Variant.DiscriminantDataType);
	FString sanitizedIdentifierName = SanitizeIdentifier(Variant.Name);
	FString cppDiscriminantName = FString::Printf(TEXT("%s_Discriminant"), *sanitizedIdentifierName);

	if (const auto* variantEnumType = Registry.EnumTypes.Find(Variant.DiscriminantDataType); variantEnumType && *variantEnumType)
	{
		const HLAEnumType& derefEnumType = **variantEnumType;

		//Discriminant - always typed
		out += TEXT("    //Discriminant - check this before reading alternatives\n");
		out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");
		out += (derefEnumType.Representation.BitSize > 8)
			? FString::Printf(TEXT("    int32 %s{};\n\n"), *cppDiscriminantName)
			: FString::Printf(TEXT("    EHLA_%s %s{};\n\n"), *sanitizedEnumName, *cppDiscriminantName);

		operatorOverload += (derefEnumType.Representation.BitSize > 8)
			? FString::Printf(TEXT("        %s = InValue->AsEnumValue();\n"), *cppDiscriminantName)
			: FString::Printf(TEXT("        %s = static_cast<EHLA_%s>(InValue->AsEnumValue());\n"), *cppDiscriminantName, *sanitizedEnumName);

		FString discriminantName;
		formEncodedElement += ResolveStructFieldToRtiTypeEncode(Registry, derefEnumType, TEXT("discriminantPrototype"), false, discriminantName);
		FString variantClass = (Variant.IsExtendable) ? TEXT("HLAextendableVariantRecord") : TEXT("HLAvariantRecord");
		formEncodedElement += FString::Printf(TEXT("        auto* encodedStruct = Out.Make<rti1516_2025::%s>(*%s);\n"), *variantClass, *discriminantName);

		toHlaValue += FString::Printf(TEXT("        result->SetFromUInt64(static_cast<uint64>(%s));\n"), *cppDiscriminantName);

		FString enumTypeCpp = HLABasicTypeToCppType(derefEnumType.Representation);
		FString enumTypeEncoding = ResolveEncodingClassName(derefEnumType);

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
						const HLABaseType& arrayElementType = Registry.FindDataType(arrayType.DataType);

						//If the Array Type's data type is an array, fixed record, or variant record, then it is represented by another generated struct
						if (arrayElementType.GetKind() == HLATypeKind::ARRAY ||
							arrayElementType.GetKind() == HLATypeKind::FIXED_RECORD ||
							arrayElementType.GetKind() == HLATypeKind::VARIANT_RECORD)
						{
							fieldToAppendToFormEncodedElement += FString::Printf(TEXT("        Out.Adopt(std::move(%s));\n"), *encodedFieldName);
							rootAppend = TEXT(".Root");
						}
					}
					catch (const std::runtime_error&)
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
					FString enumVariableName = SanitizeIdentifier(enumEntry);
					FString enumValue = FString::Printf(TEXT("EHLA_%s::%s"), *sanitizedEnumName, *enumVariableName);

					if (const int* enumIndex = derefEnumType.EnumNameToValue.Find(enumEntry))
					{
						out += FString::Printf(TEXT("    //Active for %s (%d)\n"), *enumValue, *enumIndex);
					}
					else
					{
						out += FString::Printf(TEXT("    //Active for %s\n"), *enumValue);
					}

					FString associatedDiscriminant = FString::Printf(TEXT("%s_Discriminant_Encoded"), *enumVariableName);
					FString varDeclaration = FString::Printf(TEXT("static_cast<%s>(%s)"), *enumTypeCpp, *enumValue);
					formEncodedElement += FString::Printf(TEXT("        auto* %s = Out.Make<%s>(%s);\n"), *associatedDiscriminant, *enumTypeEncoding, *varDeclaration);
					formEncodedElement += FString::Printf(TEXT("        encodedStruct->setVariant(*%s, *%s%s);\n"), *associatedDiscriminant, *encodedFieldName, *rootAppend);
				}

				formEncodedElement += fieldToAppendToFormEncodedElement;

				out += TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\")\n");
				out += FString::Printf(TEXT("    %s %s{};\n\n"), *altCpp, *altId);

				operatorOverload += ResolveStructFieldToOverloadAssignment(Registry, alternativeBaseType, altCpp, altId);
			}
			catch (const std::runtime_error&)
			{
				UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for Variant Type %s in given FOM XML."), *Alt.DataType, *Variant.Name);
			}
		}

		FString encodedDiscriminant = FString::Printf(TEXT("%s_Discriminant_Encoded"), *sanitizedIdentifierName);
		FString varDeclaration = FString::Printf(TEXT("static_cast<%s>(%s)"), *enumTypeCpp, *cppDiscriminantName);
		formEncodedElement += FString::Printf(TEXT("        auto* %s = Out.Make<%s>(%s);\n"), *encodedDiscriminant, *enumTypeEncoding, *varDeclaration);
		formEncodedElement += FString::Printf(TEXT("        encodedStruct->setDiscriminant(*%s);\n"), *encodedDiscriminant);
		formEncodedElement += TEXT("        Out.Root = encodedStruct;\n");
	}
	else
	{
		UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find enum type %s for variant %s's discriminant type in given FOM XML."), *Variant.DiscriminantDataType, *Variant.Name);
	}

	operatorOverload += TEXT("    }\n\n");

	formEncodedElement += TEXT("        return Out;\n")
		TEXT("    }\n\n");

	toHlaValue += TEXT("        return result;\n")
		TEXT("    }\n\n");

	out += operatorOverload + formEncodedElement + encode + toHlaValue + makeDefault + TEXT("};\n\n");
	out += ResolveStructAutoRegister(sanitizedPascalName);

	return out;
}

template <HLAFieldDeclaration ValueType>
FString HLACodeGenerator::EmitClass(const HLATypeRegistry& Registry, const FString& FOMFullName, const FString& ParentFOMFullName, const TMap<FString, ValueType>& FieldData, bool IsInteraction,
	FString& OutHeader, FString& OutSource) const
{
	FString splitNameResult;
	FString safeClassName = FOMFullName.Replace(TEXT("."), TEXT("_"));
	//Remove the root from the class name. Would be redundant to include it everywhere since it adds nothing to the uniqueness
	if (safeClassName.Split(TEXT("_"), nullptr, &splitNameResult))
	{
		safeClassName = splitNameResult;
	}

	safeClassName = (IsInteraction)
		? FString::Printf(TEXT("HLAGenInt_%s"), *safeClassName)
		: FString::Printf(TEXT("HLAGenObj_%s"), *safeClassName);
	safeClassName = SanitizePascal(safeClassName);

	//Give the class the appropriate parent class for inheritance
	FString parentClassName = (IsInteraction)
		? TEXT("HLAInteractionData")
		: TEXT("HLAObjectData");
	FString parentClassInclude = FString::Printf(TEXT("HLA/%s.h"), *parentClassName);
	//Remove the root from the class name. If only the root exists, use the base class data
	if (ParentFOMFullName.Split(TEXT("."), nullptr, &splitNameResult))
	{
		splitNameResult = splitNameResult.Replace(TEXT("."), TEXT("_"));

		parentClassName = (IsInteraction)
			? FString::Printf(TEXT("HLAGenInt_%s"), *splitNameResult)
			: FString::Printf(TEXT("HLAGenObj_%s"), *splitNameResult);
		parentClassInclude = FString::Printf(TEXT("%s.h"), *parentClassName);
	}

	FString factoryClassName = (IsInteraction)
		? TEXT("HLAInteractionFactory")
		: TEXT("HLAObjectFactory");

	//Header file header
	OutHeader = EmitFileHeader({ TEXT("CoreMinimal.h"), TEXT("HLAGen_Structs.h"), parentClassInclude, FString::Printf(TEXT("%s.generated.h"), *safeClassName) });

	OutHeader += (IsInteraction)
		? FString::Printf(TEXT("//HLA Interaction Class: %s\n"), *FOMFullName)
		: FString::Printf(TEXT("//HLA Object Class: %s\n"), *FOMFullName);

	OutHeader += TEXT("UCLASS(BlueprintType)\n");
	OutHeader += FString::Printf(TEXT("class U%s : public U%s\n{\n"), *safeClassName, *parentClassName);
	OutHeader += TEXT("    GENERATED_BODY()\npublic:\n");
	OutHeader += FString::Printf(TEXT("    U%s();\n\n"), *safeClassName);

	FString EncodeParameters;
	if (IsInteraction)
	{
		EncodeParameters = FString::Printf(TEXT("rti1516_2025::ParameterHandleValueMap U%s::EncodeParameters()\n{\n"), *safeClassName);
		EncodeParameters += TEXT("    rti1516_2025::ParameterHandleValueMap parameterMap;\n");
	}

	for (auto& entry : FieldData)
	{
		try
		{
			const HLABaseType& baseType = Registry.FindDataType(entry.Value.DataType);

			FString cppType = ResolveToCppDeclaration(Registry, baseType);
			FString entryVariableName = *SanitizeIdentifier(FString(entry.Key));

			OutHeader += FString::Printf(TEXT("    UPROPERTY(BlueprintReadWrite, Category=\"HLA\", meta = (HLADataType = \"%s\"))\n"), *entry.Value.DataType);
			OutHeader += FString::Printf(TEXT("    %s %s{};\n"), *cppType, *entryVariableName);

			if (IsInteraction)
			{
				OutHeader += TEXT("\n");
				EncodeParameters += EmitEncodeParameterField(Registry, entry.Key, baseType);
			}
			else
			{
				OutHeader += FString::Printf(TEXT("    UPROPERTY(BlueprintAssignable) FHLAAttributeChanged On%sChanged;\n\n"), *entryVariableName);
			}
		}
		catch (const std::runtime_error&)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for class %s in given FOM XML."), *entry.Value.DataType, *FOMFullName);
		}
	}

	if (IsInteraction)
	{
		EncodeParameters += TEXT("    parameterMap.merge(Super::EncodeParameters());\n")
			TEXT("    return parameterMap;\n")
			TEXT("}\n\n");

		OutHeader += TEXT("protected:\n")
			TEXT("    virtual rti1516_2025::ParameterHandleValueMap EncodeParameters() override;\n");
	}

	OutHeader += TEXT("};\n");

	//Source file header
	OutSource += EmitFileHeader({ FString::Printf(TEXT("%s.h"), *safeClassName), TEXT("HLA/HLAValue.h"), FString::Printf(TEXT("HLA/%s.h"), *factoryClassName) }, false);

	//Constructor
	OutSource += FString::Printf(TEXT("U%s::U%s()\n{\n"), *safeClassName, *safeClassName);
	OutSource += FString::Printf(TEXT("    FomClassName = TEXT(\"%s\");\n"), *FOMFullName);
	OutSource += TEXT("}\n\n") + EncodeParameters;

	//Auto-registration block -- Registers the class on startup by adding it to the object/interaction factory for later lookup
	OutSource += FString::Printf(
		TEXT("namespace\n{\n")
		TEXT("    struct FAutoRegister_%s\n    {\n")
		TEXT("        FAutoRegister_%s()\n        {\n")
		TEXT("            U%s::EnqueueRegistration<U%s>(\n")
		TEXT("                TEXT(\"%s\"));\n")
		TEXT("        }\n    };\n")
		TEXT("    static FAutoRegister_%s GAutoRegister_%s;\n}\n"),
		*safeClassName, *safeClassName, *factoryClassName, *safeClassName, *FOMFullName, *safeClassName, *safeClassName);

	return safeClassName;
}

FString HLACodeGenerator::EmitEncodeParameterField(const HLATypeRegistry& Registry, const FString& FieldName, const HLABaseType& FieldBaseType) const
{
	FString encodeParameterField;
	FString safeField = SanitizeIdentifier(FieldName);

	switch (FieldBaseType.GetKind())
	{
	case HLATypeKind::BASIC:
		encodeParameterField += FString::Printf(TEXT("    UHLAValue* %s_HlaValue = NewObject<UHLAValue>();\n"), *safeField);
		encodeParameterField += FString::Printf(TEXT("    %s_HlaValue%s(%s);\n"), *safeField, *HLABasicTypeToSetter(static_cast<const HLABasicType&>(FieldBaseType)), *FieldName);
		encodeParameterField += FString::Printf(TEXT("    EncodeParameterIntoValueMap(TEXT(\"%s\"), %s_HlaValue, parameterMap);\n\n"), *FieldName, *safeField);
		break;
	case HLATypeKind::SIMPLE:
		encodeParameterField += FString::Printf(TEXT("    UHLAValue* %s_HlaValue = NewObject<UHLAValue>();\n"), *safeField);
		encodeParameterField += FString::Printf(TEXT("    %s_HlaValue%s(%s);\n"), *safeField, *HLABasicTypeToSetter(static_cast<const HLASimpleType&>(FieldBaseType).Representation), *FieldName);
		encodeParameterField += FString::Printf(TEXT("    EncodeParameterIntoValueMap(TEXT(\"%s\"), %s_HlaValue, parameterMap);\n\n"), *FieldName, *safeField);
		break;
	case HLATypeKind::ENUM:
	{
		encodeParameterField += FString::Printf(TEXT("    UHLAValue* %s_HlaValue = NewObject<UHLAValue>();\n"), *safeField);
		encodeParameterField += FString::Printf(TEXT("    %s_HlaValue->SetFromUInt64(static_cast<uint64>(%s));\n"), *safeField, *FieldName);
		encodeParameterField += FString::Printf(TEXT("    EncodeParameterIntoValueMap(TEXT(\"%s\"), %s_HlaValue, parameterMap);\n\n"), *FieldName, *safeField);
		break;
	}
	case HLATypeKind::ARRAY:
	{
		FString arrayElementDataType = static_cast<const HLAArrayType&>(FieldBaseType).DataType;

		try
		{
			const HLABaseType& attributeArrayType = Registry.FindDataType(arrayElementDataType);

			//If the Array Type's data type is an array, fixed record, or variant record, then it is represented by another generated struct
			if (attributeArrayType.GetKind() == HLATypeKind::ARRAY ||
				attributeArrayType.GetKind() == HLATypeKind::FIXED_RECORD ||
				attributeArrayType.GetKind() == HLATypeKind::VARIANT_RECORD)
			{
				encodeParameterField += FString::Printf(TEXT("    EncodeParameterIntoValueMap(TEXT(\"%s\"), %s.ToHLAValue(), parameterMap);\n\n"), *FieldName, *safeField);
			}
			else
			{
				bool isFString = false;
				if (attributeArrayType.GetKind() == HLATypeKind::SIMPLE)
				{
					const HLASimpleType& simpleType = static_cast<const HLASimpleType&>(attributeArrayType);
					isFString = simpleType.Representation.Semantic == HLASemantic::WCHAR || simpleType.Representation.Semantic == HLASemantic::CHAR;
				}

				if (isFString)
				{
					encodeParameterField += FString::Printf(TEXT("    UHLAValue* %s_HlaValue = NewObject<UHLAValue>();\n"), *safeField);
					encodeParameterField += FString::Printf(TEXT("    %s_HlaValue->SetFromString(%s);\n"), *safeField, *safeField);
					encodeParameterField += FString::Printf(TEXT("    EncodeParameterIntoValueMap(TEXT(\"%s\"), %s_HlaValue, parameterMap);\n\n"), *FieldName, *safeField);
				}
				else
				{
					encodeParameterField += FString::Printf(TEXT("    UHLAValue* %s_HlaValue = NewObject<UHLAValue>();\n"), *safeField);

					encodeParameterField += FString::Printf(TEXT("    for (auto& arrayEntry : %s)\n"), *safeField);
					encodeParameterField += TEXT("    {\n");

					switch (attributeArrayType.GetKind())
					{
					case HLATypeKind::BASIC:
						encodeParameterField += TEXT("        UHLAValue* arrayValueEntry = NewObject<UHLAValue>();\n");
						encodeParameterField += FString::Printf(TEXT("        arrayValueEntry%s(arrayEntry);\n"), *HLABasicTypeToSetter(static_cast<const HLABasicType&>(FieldBaseType)));
						break;
					case HLATypeKind::SIMPLE:
						encodeParameterField += TEXT("        UHLAValue* arrayValueEntry = NewObject<UHLAValue>();\n");
						encodeParameterField += FString::Printf(TEXT("        arrayValueEntry%s(arrayEntry);\n"), *HLABasicTypeToSetter(static_cast<const HLASimpleType&>(FieldBaseType).Representation));
						break;
					case HLATypeKind::ENUM:
						encodeParameterField += TEXT("        UHLAValue* arrayValueEntry = NewObject<UHLAValue>();\n");
						encodeParameterField += FString::Printf(TEXT("        arrayValueEntry->SetFromUInt64(static_cast<uint64>(arrayEntry));\n"));
						break;
					case HLATypeKind::ARRAY:
					case HLATypeKind::FIXED_RECORD:
					case HLATypeKind::VARIANT_RECORD:
						//Handled above
						break;
					}

					encodeParameterField += FString::Printf(TEXT("        %s_HlaValue->ArrayElements.Add(arrayValueEntry);\n"), *safeField);
					encodeParameterField += TEXT("    }\n");


					encodeParameterField += FString::Printf(TEXT("    EncodeParameterIntoValueMap(TEXT(\"%s\"), %s_HlaValue, parameterMap);\n\n"), *FieldName, *safeField);
				}
			}
		}
		catch (const std::runtime_error&)
		{
			UE_LOG(LogHLACodeGen, Error, TEXT("Failed to find data type %s for the Array Type %s."), *arrayElementDataType, *FieldName);
		}
		break;
	}
	case HLATypeKind::FIXED_RECORD:
	case HLATypeKind::VARIANT_RECORD:
		encodeParameterField += FString::Printf(TEXT("    EncodeParameterIntoValueMap(TEXT(\"%s\"), %s.ToHLAValue(), parameterMap);\n\n"), *FieldName, *safeField);
		break;
	}

	return encodeParameterField;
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

void HLACodeGenerator::WriteMetaFile(const HLATypeRegistry& Registry, const FString& OutputDir, const TArray<FFilePath>& FOMFilePaths) const
{
	FString hashedFiles;
	for (int32 i = 0; i < FOMFilePaths.Num(); ++i)
	{
		FString filePath = FOMFilePaths[i].FilePath.Replace(TEXT("\\"), TEXT("/"));
		FString hash = HashFile(FOMFilePaths[i]);

		hashedFiles += FString::Printf(
			TEXT("        {\n")
			TEXT("            \"Path\": \"%s\",\n")
			TEXT("            \"Hash\": \"%s\"\n")
			TEXT("        %s"),
			*filePath,
			*hash,
			(i < FOMFilePaths.Num() - 1) ? TEXT("},\n") : TEXT("}\n")
		);
	}

	FString meta = FString::Printf(
		TEXT("{\n")
		TEXT("    \"GeneratedAt\": \"%s\",\n")
		TEXT("    \"EnumCount\": %d,\n")
		TEXT("    \"StructCount\": %d,\n")
		TEXT("    \"VariantCount\": %d,\n")
		TEXT("    \"ObjectClassCount\": %d,\n")
		TEXT("    \"InteractionClassCount\": %d,\n")
		TEXT("    \"TrackedFiles\":\n")
		TEXT("    [\n")
		TEXT("%s")
		TEXT("    ]\n")
		TEXT("}\n"),
		*FDateTime::UtcNow().ToString(),
		Registry.EnumTypes.Num(),
		Registry.FixedTypes.Num(),
		Registry.VariantTypes.Num(),
		Registry.Objects.Num(),
		Registry.Interactions.Num(),
		*hashedFiles);

	WriteFile(OutputDir, TEXT("HLA_Generated.meta"), meta);
}

FString HLACodeGenerator::HashFile(const FFilePath& FilePath)
{
	FString content;
	if (!FFileHelper::LoadFileToString(content, *FilePath.FilePath))
	{
		return TEXT("invalid");
	}
	return FMD5::HashAnsiString(*content);
}

TMap<FString, FString> HLACodeGenerator::ReadStoredHashes()
{
	TMap<FString, FString> hashMap;
	//Get the location of the GRILL DIS Plugin folder
	TSharedPtr<IPlugin> GrillDIS = IPluginManager::Get().FindPlugin("GRILLDISForUnreal");

	if (GrillDIS)
	{
		FString outputDir = FPaths::ConvertRelativePathToFull(GrillDIS->GetBaseDir().Append("\\Source\\DISRuntime\\Generated"));
		FString metaPath = FPaths::Combine(outputDir, TEXT("HLA_Generated.meta"));
		FString content;
		if (!FFileHelper::LoadFileToString(content, *metaPath))
		{
			return hashMap;
		}

		//Regex pattern to matching individual hashed file entries:
		FRegexPattern entryPattern(TEXT("\"Path\":\\s*\"([^\"]+)\",[\\s\\S]*?\"Hash\":\\s*\"([^\"]+)\""));
		FRegexMatcher matcher(entryPattern, content);

		while (matcher.FindNext())
		{
			FString Path = matcher.GetCaptureGroup(1);
			FString Hash = matcher.GetCaptureGroup(2);
			hashMap.Add(Path, Hash);
		}
	}

	return hashMap;
}

bool HLACodeGenerator::CompareStoredHashes(const TArray<FFilePath>& FilePathsToCompare)
{
	TMap<FString, FString> storedHashes = ReadStoredHashes();

	// If counts don't match, something was added or removed
	if (storedHashes.Num() != FilePathsToCompare.Num())
	{
		return false;
	}

	// Check each file's hash against the stored version
	for (const FFilePath& filePath : FilePathsToCompare)
	{
		FString normalizedPath = filePath.FilePath;
		FPaths::NormalizeFilename(normalizedPath); // Ensures slashes match what you saved

		const FString* foundHash = storedHashes.Find(normalizedPath);
		if (!foundHash)
		{
			// File is brand new to the list
			return false;
		}

		FString currentHash = HashFile(filePath);
		if (currentHash != *foundHash)
		{
			// File content changed
			return false;
		}
	}

	// All files match their stored hashes
	return true;
}
