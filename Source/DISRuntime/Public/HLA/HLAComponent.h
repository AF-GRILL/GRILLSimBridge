// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAInteractionData.h"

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

/**
 * The HLAComponent handles basic functionality needed in HLA send and receive components.
 * It should be attached to actors where receiving HLA is desired.
 */
UCLASS(Abstract)
class DISRUNTIME_API UHLAComponent : public UActorComponent
{
	GENERATED_BODY()

public:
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

	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|HLA Component")
	void BindToDirectedInteraction(TSubclassOf<UHLAInteractionData> InteractionClass, const FHLAInteractionHandler& Handler)
	{
		DirectedDispatcher.Bind(InteractionClass, Handler);
	}

	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|HLA Component")
	void UnbindFromDirectedInteraction(TSubclassOf<UHLAInteractionData> InteractionClass, const FHLAInteractionHandler& Handler)
	{
		DirectedDispatcher.Unbind(InteractionClass, Handler);
	}

	/** The object instance of the generated HLA Object class that represents this HLA Object */
	UPROPERTY()
	TObjectPtr<UHLAObjectData> HlaObjectData;

private:
	FHLAInteractionDispatcher DirectedDispatcher;
};
