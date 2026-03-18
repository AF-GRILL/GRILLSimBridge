// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <string>
#include <vector>
#include <unordered_map>

#include "CoreMinimal.h"
#include "HLA/HLATypeRegistryDefs.h"

/**
 * 
 */
class DISRUNTIME_API UHLATypeRegistry
{
public:
	UHLATypeRegistry();
	~UHLATypeRegistry();

    std::unordered_map<std::string, HLAObject> Objects;
    std::unordered_map<std::string, HLAInteraction> Interactions;
    std::unordered_map<std::string, HLABasicType> BasicTypes;
    std::unordered_map<std::string, HLASimpleType> SimpleTypes;
    std::unordered_map<std::string, HLAEnumType> EnumTypes;
    std::unordered_map<std::string, HLAArrayType> ArrayTypes;
    std::unordered_map<std::string, HLAFixedType> FixedTypes;
    std::unordered_map<std::string, HLAVariantType> VariantTypes;
};
