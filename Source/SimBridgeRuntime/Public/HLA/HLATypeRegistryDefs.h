// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLADataElementValue.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Third party headers
#include <RTI/encoding/DataElement.h>

//Standard library headers
#include <functional>

enum class HLASemantic
{
	NONE,
	BOOL,
	CHAR,
	WCHAR,
	OCTET
};

enum class HLAPrimitiveType
{
	FLOAT,
	DOUBLE,
	INT8,
	INT16,
	INT32,
	INT64,
	UINT8,
	UINT16,
	UINT32,
	UINT64,
	UNKNOWN
};

enum class HLATypeKind
{
	UNKNOWN,
	BASIC,
	SIMPLE,
	ENUM,
	ARRAY,
	FIXED_RECORD,
	VARIANT_RECORD
};

struct HLAObjectAttribute
{
	FString Name;
	FString DataType; //Name of another HLA Data Type
	bool IsShared;
};

struct HLAObject
{
	FString ParentFullName;
	FString FullName;
	FString Name;
	bool IsShared;

	TMap<FString, HLAObjectAttribute> DeclaredAttributes;
};

struct HLAInteractionParameter
{
	FString Name;
	FString DataType; //Name of another HLA Data Type
};

struct HLAInteraction
{
	FString ParentFullName;
	FString FullName;
	FString Name;
	bool IsShared;

	TMap<FString, HLAInteractionParameter> DeclaredParameters;
};

struct HLAFixedField
{
	FString Name;
	FString DataType; //Name of another HLA Data Type
};

struct HLAVariantAlternative
{
	FString Name;
	TArray<FString> Enumerators;
	FString DataType; //Name of another HLA Data Type
};

struct HLABaseType
{
	FString Name;
	FString DataElementClassName;
	std::function<std::unique_ptr<rti1516_2025::DataElement>()> CreateDataElement;
	std::function<std::unique_ptr<rti1516_2025::DataElement>(const HLADataElementValue&)> CreateDataElementFromValue;
	std::function<HLADataElementValue(const rti1516_2025::DataElement&)> ExtractValueFromDataElement;

	HLABaseType() : TypeKind(HLATypeKind::UNKNOWN) {}

	HLABaseType(HLATypeKind TypeKind) : TypeKind(TypeKind) {}

	HLATypeKind GetKind() const { return TypeKind; }

private:
	HLATypeKind TypeKind;
};

struct HLABasicType : HLABaseType
{
	int BitSize;
	bool BigEndian;
	HLAPrimitiveType PrimitiveType;
	HLASemantic Semantic;
	FString Encoding;

	HLABasicType() : HLABaseType(HLATypeKind::BASIC) {}

	int GetByteSize() const { return BitSize / 8; }

	bool IsSigned() const
	{
		return (PrimitiveType != HLAPrimitiveType::UINT8
			&& PrimitiveType != HLAPrimitiveType::UINT16
			&& PrimitiveType != HLAPrimitiveType::UINT32
			&& PrimitiveType != HLAPrimitiveType::UINT64);
	}
};

struct HLASimpleType : HLABaseType
{
	FString RepresentationName; //Used for resolving representation type after FOM load
	HLABasicType Representation;

	HLASimpleType() : HLABaseType(HLATypeKind::SIMPLE) {}
};

struct HLAEnumType : HLABaseType
{
	FString RepresentationName; //Used for resolving representation type after FOM load
	HLABasicType Representation;
	TMap<int, FString> EnumEntries;
	TMap<FString, int> EnumNameToValue;

	HLAEnumType() : HLABaseType(HLATypeKind::ENUM) {}
};

struct HLAArrayType : HLABaseType
{
	FString DataType; //Name of another HLA Data Type
	bool IsVariableArray;
	uint32_t FixedArrayCardinality;
	FString Encoding;

	HLAArrayType() : HLABaseType(HLATypeKind::ARRAY) {}
};

struct HLAFixedType : HLABaseType
{
	TArray<HLAFixedField> Fields;
	FString Encoding;

	HLAFixedType() : HLABaseType(HLATypeKind::FIXED_RECORD) {}
};

struct HLAVariantType : HLABaseType
{
	FString DiscriminantName;
	FString DiscriminantDataType; //Name of another HLA Data Type
	TArray<HLAVariantAlternative> Alternatives;
	TMap<FString, HLAVariantAlternative> EnumToAlternatives;
	bool IsExtendable;
	FString Encoding;

	HLAVariantType() : HLABaseType(HLATypeKind::VARIANT_RECORD) {}
};