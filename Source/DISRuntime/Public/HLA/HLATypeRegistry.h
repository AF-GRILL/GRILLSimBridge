// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <string>
#include <unordered_map>

#include "CoreMinimal.h"
#include "HLATypeRegistryDefs.h"

/**
 * 
 */
class DISRUNTIME_API HLATypeRegistry
{
public:
	HLATypeRegistry();
	~HLATypeRegistry();

    const HLABaseType& FindDataType(const FString& DataTypeToFind) const;
    void ClearAllTypes();

    TMap<FString, HLAObject> Objects;
    TMap<FString, HLAInteraction> Interactions;
    TMap<FString, HLABasicType> BasicTypes;
    TMap<FString, HLASimpleType> SimpleTypes;
    TMap<FString, HLAEnumType> EnumTypes;
    TMap<FString, HLAArrayType> ArrayTypes;
    TMap<FString, HLAFixedType> FixedTypes;
    TMap<FString, HLAVariantType> VariantTypes;
};
