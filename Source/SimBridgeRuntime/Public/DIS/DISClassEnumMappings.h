// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "EnumsAndStructs/DISEnumsAndStructs.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Generated header
#include "DISClassEnumMappings.generated.h"

USTRUCT()
struct FDISClassEnumStruct
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|DIS|Structs")
		FString FriendlyName;

	UPROPERTY(EditAnywhere, meta = (MustImplement = "/Script/SimBridgeRuntime.DISInterface"), Category = "GRILL SimBridge|DIS|Structs")
		TSoftClassPtr<AActor> DISEntity;

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|DIS|Structs")
		TArray<FEntityType> AssociatedDISEnumerations;
};

/**
 * 
 */
UCLASS(BlueprintType)
class SIMBRIDGERUNTIME_API UDISClassEnumMappings : public UObject
{
	GENERATED_BODY()
	
public:

	UPROPERTY(EditAnywhere,	Meta = (DisplayName = "DIS Class Enumeration Mappings", Tooltip = "Mappings between DIS enumerations and associated actors.", TitleProperty = "FriendlyName"), Category = "GRILL SimBridge|DIS|DIS Enum Mappings")
		TArray<FDISClassEnumStruct> DISClassEnumArray;
};
