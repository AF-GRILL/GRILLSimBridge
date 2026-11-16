// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAEnumsAndStructs.h"

//Unreal Engine headers
#include "Components/ActorComponent.h"
#include "CoreMinimal.h"

//Generated header
#include "HLAComponent.generated.h"

//Forward declarations
class UHLAValue;
class UHLAInteractionData;
class UHLAObjectData;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAComponent, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDirectedInteractionReceived, UHLAInteractionData*, InteractionData);

/**
 * The HLAComponent handles basic functionality needed in HLA send and receive components.
 * It should be attached to actors where receiving HLA is desired.
 */
UCLASS(Abstract)
class DISRUNTIME_API UHLAComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/**
	 * Called after a directed interaction is by the component.
	 * Passes a struct containing the interaction class name and interaction parameter data that was received as parameters.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Component|Event")
	FDirectedInteractionReceived OnReceivedDirectedInteraction;

	// Sets default values for this component's properties
	UHLAComponent();

	/**
	 * Dispatcher passthrough for handling interactions directed to this object.
	 * @param DirectedInteraction The directed interaction.
	 */
	UFUNCTION()
	void HandleDirectedInteraction(UHLAInteractionData* DirectedInteraction);

	/**
	 * Gets the HLA Object Instance Name represented by this component.
	 * @return The HLA Object Instance Name.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Component")
	FString GetObjectInstanceName();

	/**
	 * Gets the HLA Object Data representing this component.
	 * @return The HLA Object Data.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Component")
	UHLAObjectData* GetHLAObjectData();

	/** The object instance of the generated HLA Object class that represents this HLA Object */
	UPROPERTY()
	TObjectPtr<UHLAObjectData> HlaObjectData;
};
