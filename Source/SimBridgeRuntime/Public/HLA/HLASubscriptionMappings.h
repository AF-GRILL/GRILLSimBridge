// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"

//Generated header
#include "HLASubscriptionMappings.generated.h"

//Forward declarations
class UHLAObjectData;
class UHLAInteractionData;

USTRUCT()
struct FHLAObjectSubscription
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|HLA|Structs")
	FString FriendlyName;

	UPROPERTY(EditAnywhere, meta = (Tooltip = "The Unreal Engine actor that will represent this FOM object. Leave empty for no actor representation.", MustImplement = "/Script/SimBridgeRuntime.HLAInterface"),
		Category = "GRILL SimBridge|HLA|Structs")
	TSoftClassPtr<AActor> HLAObject;

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|HLA|Structs", meta = (Tooltip = "The FOM object to subscribe to."))
	TSubclassOf<UHLAObjectData> ObjectClass;

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|HLA|Structs", meta = (Tooltip = "The FOM attributes of the given class name for this HLA Object to subscribe to. Example attribute types: Health, Marking, Spatial"))
	TArray<FString> AttributesToSubscribeTo;

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|HLA|Structs", meta = (Tooltip = "The directed FOM interactions this HLA Object should to subscribe to."))
	TArray<TSubclassOf<UHLAInteractionData>> DirectedInteractionsToSubscribeTo;
};

USTRUCT()
struct FHLAInteractionSubscription
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|HLA|Structs")
	FString FriendlyName;

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|HLA|Structs", meta = (Tooltip = "The FOM interaction to subscribe to."))
	TSubclassOf<UHLAInteractionData> InteractionClass;
};

/**
 *
 */
UCLASS(BlueprintType)
class SIMBRIDGERUNTIME_API UHLASubscriptionMappings : public UObject
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, Meta = (DisplayName = "HLA Object Handle Mappings", Tooltip = "HLA Object Handles to subscribe to and their associated actor.", TitleProperty = "FriendlyName"), Category = "GRILL SimBridge|HLA|Subscription Mappings")
	TArray<FHLAObjectSubscription> HLAObjectSubscriptions;
	UPROPERTY(EditAnywhere, Meta = (DisplayName = "HLA Interaction Handle Mappings", Tooltip = "HLA Interaction Handles to subscribe to.", TitleProperty = "FriendlyName"), Category = "GRILL SimBridge|HLA|Subscription Mappings")
	TArray<FHLAInteractionSubscription> HLAInteractionSubscriptions;
};
