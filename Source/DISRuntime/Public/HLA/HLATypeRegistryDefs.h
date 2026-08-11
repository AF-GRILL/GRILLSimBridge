// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <string>
#include <vector>
#include <unordered_map>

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
	FString DataType; //reference to an HLAType
	bool IsShared;
};

struct HLAObject
{
	FString FullName;
	FString Name;
	bool IsShared;

	TMap<FString, HLAObjectAttribute> Attributes;
};

struct HLAInteractionParameter
{
	FString Name;
	FString DataType; //reference to an HLAType
};

struct HLAInteraction
{
	FString FullName;
	FString Name;
	bool IsShared;

	TMap<FString, HLAInteractionParameter> Parameters;
};

struct HLAFixedField
{
	FString Name;
	FString DataType; //reference to another HLAType
};

struct HLAVariantAlternative
{
	FString Name;
	TArray<FString> Enumerators;
	FString DataType; //reference to another HLAType
};

struct HLABaseType
{
	FString Name;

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
	bool IsFomType;

	HLABasicType() : HLABaseType(HLATypeKind::BASIC) {}

	int GetByteSize() const { return BitSize / 8; }

	bool IsSigned() const
	{
		return (PrimitiveType != HLAPrimitiveType::UINT8
			|| PrimitiveType != HLAPrimitiveType::UINT16
			|| PrimitiveType != HLAPrimitiveType::UINT32
			|| PrimitiveType != HLAPrimitiveType::UINT64);
	}
};

struct HLASimpleType : HLABaseType
{
	HLABasicType Representation;

	HLASimpleType() : HLABaseType(HLATypeKind::SIMPLE) {}
};

struct HLAEnumType : HLABaseType
{
	HLABasicType Representation;
	TMap<int, FString> EnumEntries;

	HLAEnumType() : HLABaseType(HLATypeKind::ENUM) {}
};

struct HLAArrayType : HLABaseType
{
	FString DataType; //reference to another HLAType
	bool IsVariableArray;
	uint32_t FixedArrayCardinality;

	HLAArrayType() : HLABaseType(HLATypeKind::ARRAY) {}
};

struct HLAFixedType : HLABaseType
{
	std::vector<HLAFixedField> Fields;

	HLAFixedType() : HLABaseType(HLATypeKind::FIXED_RECORD) {}
};

struct HLAVariantType : HLABaseType
{
	FString DiscriminantName;
	FString DiscriminantDataType; //reference to another HLAType
	TArray<HLAVariantAlternative> Alternatives;
	TMap<FString, HLAVariantAlternative> EnumToAlternatives;

	HLAVariantType() : HLABaseType(HLATypeKind::VARIANT_RECORD) {}
};