// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "HLAObjectHandleMappings.generated.h"

USTRUCT()
struct FHLAObjectActorStruct
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|DIS")
		FString FriendlyName;

	UPROPERTY(EditAnywhere, meta = (MustImplement = "/Script/DISRuntime.HLAInterface"), Category = "GRILL DIS|Structs")
		TSoftClassPtr<AActor> HLAObject;

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|HLA")
		FString RtiObjectClassName;

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|HLA")
		TArray<FString> AttributesToSubscribeTo;
};

/**
 * 
 */
UCLASS(BlueprintType)
class DISRUNTIME_API UHLAObjectHandleMappings : public UObject
{
	GENERATED_BODY()
	
public:

	UPROPERTY(EditAnywhere,	Meta = (DisplayName = "HLA Object Handle Mappings", Tooltip = "Mappings between HLA Object Handles and associated actors.", TitleProperty = "FriendlyName"), Category = "GRILL DIS")
		TArray<FHLAObjectActorStruct> HLAObjectActorArray;
};
