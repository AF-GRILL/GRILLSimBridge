// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLATypeRegistryDefs.h"

DECLARE_LOG_CATEGORY_EXTERN(LogHLACodeGen, Log, All);

//Forward declarations
class HLATypeRegistry;
class UDISPluginSettings;

/**
 *
 */
class DISRUNTIME_API HLACodeGenerator
{
public:
	HLACodeGenerator();
	~HLACodeGenerator();

	static FString HashFile(const FString& FilePath);
	static FString ReadStoredHash();
	static bool CompareStoredHash(const FString& FilePathToCompareAgainst);

	void GenerateFOMCode(const HLATypeRegistry& Registry, const FString& FOMFullFilePath);

private:
	FString CreateDefaultOutputDirectory() const;
	void CleanseGeneratedFiles(FString OutputDir) const;
	FString HLABasicTypeToCppType(const HLABasicType& BasicType) const;
	FString HLABasicTypeToAccessor(const HLABasicType& BasicType) const;
	FString HLABasicTypeToSetter(const HLABasicType& BasicType) const;
	FString ResolveAccessor(const HLABaseType& BaseType) const;
	FString ResolveToCppDeclaration(const HLATypeRegistry& Registry, const HLABaseType& BaseType, bool IfArrayAppendTArray = true) const;
	FString ResolveArrayToOverloadAssignment(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType, const HLABaseType& ArrayDataType, const FString& VariableCppType, const FString& VariableName, bool IsStructField) const;
	FString ResolveStructFieldToOverloadAssignment(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableCppType, const FString& VariableName) const;
	FString ResolveArrayToHlaValue(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType, const HLABaseType& ArrayDataType, const FString& VariableName, bool IsStructField) const;
	FString ResolveStructFieldToHlaValue(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableName) const;
	FString ResolveEncodingClassName(const HLABaseType& BaseType) const;
	FString ResolveArrayToRtiTypeEncode(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType, const HLABaseType& ArrayDataType, const FString& VariableName, const FString& EncodedFieldName) const;
	FString ResolveStructFieldToRtiTypeEncode(const HLATypeRegistry& Registry, const HLABaseType& BaseType, const FString& VariableName, bool InitializeRtiType, FString& EncodedFieldName) const;
	FString ResolveDiscriminantToRtiTypeEncode(const HLAEnumType& EnumType, const FString& VariableName, const FString& EnumValue, FString& EncodedDiscriminantName) const;
	FString ResolveStructAutoRegister(const FString& StructName) const;
	TArray<FString> TopologicalSortDataTypes(const HLATypeRegistry& Registry) const;
	void VisitDataType(const FString& Name, TMap<FString, TSet<FString>>& DataTypeDeps, TSet<FString>& Visited, TArray<FString>& Sorted) const;
	FString SanitizeIdentifier(const FString& NameToSanitize) const;
	FString SanitizePascal(const FString& RawName) const;
	bool ShouldSkipObjectClass(const UDISPluginSettings* DisSettings, const HLAObject& ObjClass) const;
	bool ShouldSkipInteractionClass(const UDISPluginSettings* DisSettings, const HLAInteraction& IntClass) const;
	FString EmitFileHeader(const TArray<FString>& Includes) const;
	FString EmitEnum(const HLAEnumType& EnumType) const;
	FString EmitArray(const HLATypeRegistry& Registry, const HLAArrayType& ArrayType) const;
	FString EmitStruct(const HLATypeRegistry& Registry, const HLAFixedType& FixedType) const;
	FString EmitVariant(const HLATypeRegistry& Registry, const HLAVariantType& Variant) const;
	template<typename Map>
	void EmitClass(const HLATypeRegistry& Registry, const FString& FOMClassName, const Map& FieldData, const FString& ParentClassName, const FString& GeneratedPrefix,
		const FString& FactoryClassName, const FString& AccessorFunctionName, FString& OutHeader, FString& OutSource) const;
	void EmitPostDecodeField(const HLATypeRegistry& Registry, const FString& AccessorFunctionName, const FString& FieldName, const HLABaseType& FieldBaseType, FString& Out) const;

	void WriteFile(const FString& OutputDir, const FString& RelativePath, const FString& Content) const;
	void WriteMetaFile(const HLATypeRegistry& Registry, const FString& OutputDir, const FString& FOMFullFilePath) const;

	static const TSet<FString> ReservedKeywords;
};
