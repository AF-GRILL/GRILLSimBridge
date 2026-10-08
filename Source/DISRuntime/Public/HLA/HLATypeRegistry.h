// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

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
	const HLAObjectAttribute* FindObjectAttribute(const FString& ObjectName, const FString& AttributeName) const;
	const HLAInteractionParameter* FindInteractionParameter(const FString& InteractionName, const FString& ParameterName) const;
	void ClearAllTypes();

	TMap<FString, TSharedPtr<HLAObject>> Objects;
	TMap<FString, TSharedPtr<HLAInteraction>> Interactions;
	TMap<FString, TSharedPtr<HLABasicType>> BasicTypes;
	TMap<FString, TSharedPtr<HLASimpleType>> SimpleTypes;
	TMap<FString, TSharedPtr<HLAEnumType>> EnumTypes;
	TMap<FString, TSharedPtr<HLAArrayType>> ArrayTypes;
	TMap<FString, TSharedPtr<HLAFixedType>> FixedTypes;
	TMap<FString, TSharedPtr<HLAVariantType>> VariantTypes;
};
