// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "Components/ActorComponent.h"
#include "CoreMinimal.h"

//Generated header
#include "HLAComponent.generated.h"

//Forward declarations
class UHLAObjectData;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAComponent, Log, All);

/**
 * The HLAComponent handles basic functionality needed in HLA send and receive components.
 * It should be attached to actors where receiving HLA is desired.
 */
UCLASS(Abstract)
class SIMBRIDGERUNTIME_API UHLAComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UHLAComponent();

	/**
	 * Gets the HLA Object Data representing this component.
	 * @return The HLA Object Data.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Component")
	UHLAObjectData* GetHLAObjectData();

	/** The object instance of the generated HLA Object class that represents this HLA Object */
	UPROPERTY()
	TObjectPtr<UHLAObjectData> HlaObjectData;
};
