// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <string>
#include <vector>
#include <unordered_map>

enum class HLASemantic
{
    NONE,
    BYTE,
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
    std::string Name;
    std::string DataType; //reference to an HLAType
};

struct HLAObject
{
    std::string Name;
    struct HLAObject* Parent;

    std::unordered_map<std::string, HLAObjectAttribute> Attributes;
};

struct HLAInteractionParameter
{
    std::string Name;
    std::string DataType; //reference to an HLAType
};

struct HLAInteraction
{
    std::string Name;
    struct HLAInteraction* Parent;

    std::vector<HLAInteractionParameter> Parameters;
};

struct HLAFixedField
{
    std::string Name;
    std::string DataType; //reference to another HLAType
};

struct HLAVariantAlternative
{
    std::string Name;
    std::string Enumerator;
    std::string DataType; //reference to another HLAType
};

struct HLABaseType
{
    std::string Name;

    HLABaseType(HLATypeKind TypeKind) : TypeKind(TypeKind) {}

    HLATypeKind GetKind() const { return TypeKind; }

private:
    HLATypeKind TypeKind = HLATypeKind::UNKNOWN;
};

struct HLABasicType : HLABaseType
{
    int BitSize;
    bool BigEndian;
    HLAPrimitiveType PrimitiveType;
    HLASemantic Semantic;

    HLABasicType() : HLABaseType(HLATypeKind::BASIC) {}

    int GetByteSize() const { return BitSize / 8; }
};

struct HLASimpleType : HLABaseType
{
    HLABasicType Representation;

    HLASimpleType() : HLABaseType(HLATypeKind::SIMPLE) {}
};

struct HLAEnumType : HLABaseType
{
    HLABasicType Representation;
    std::unordered_map<int, std::string> EnumEntries;

    HLAEnumType() : HLABaseType(HLATypeKind::ENUM) {}
};

struct HLAArrayType : HLABaseType
{
    std::string DataType;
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
    std::string DataType;
    std::unordered_map<std::string, HLAVariantAlternative> Alternatives;

    HLAVariantType() : HLABaseType(HLATypeKind::VARIANT_RECORD) {}
};