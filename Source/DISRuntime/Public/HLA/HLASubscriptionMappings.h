// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAObjectClassData.h"
#include "HLAInteractionClassData.h"
#include "HLASubscriptionMappings.generated.h"

USTRUCT()
struct FHLAObjectSubscription
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|DIS")
	FString FriendlyName;

	UPROPERTY(EditAnywhere, meta = (MustImplement = "/Script/DISRuntime.HLAInterface"), Category = "GRILL DIS|Structs")
	TSoftClassPtr<AActor> HLAObject;

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|HLA")
	TSubclassOf<UHLAObjectClassData> ObjectClass;

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|HLA", meta = (Tooltip = "The FOM attributes of the given class name for this HLA Object to subscribe to. Example attribute types: Health, Marking, Spatial"))
	TArray<FString> AttributesToSubscribeTo;
};

USTRUCT()
struct FHLAInteractionSubscription
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|DIS")
	FString FriendlyName;

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|HLA")
	TSubclassOf<UHLAInteractionClassData> InteractionClass;

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|Structs|HLA", meta = (Tooltip = "The FOM parameters of the given interaction name to handle. Example parameter types: EventIdentifier, ExplosiveForce"))
	TArray<FString> ParametersToHandle;
};

/**
 *
 */
UCLASS(BlueprintType)
class DISRUNTIME_API UHLASubscriptionMappings : public UObject
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, Meta = (DisplayName = "HLA Object Handle Mappings", Tooltip = "HLA Object Handles to subscribe to and their associated actor.", TitleProperty = "FriendlyName"), Category = "GRILL DIS")
	TArray<FHLAObjectSubscription> HLAObjectSubscriptions;
	UPROPERTY(EditAnywhere, Meta = (DisplayName = "HLA Interaction Handle Mappings", Tooltip = "HLA Interaction Handles to subscribe to.", TitleProperty = "FriendlyName"), Category = "GRILL DIS")
	TArray<FHLAInteractionSubscription> HLAInteractionSubscriptions;
};
