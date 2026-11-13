// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAEnumsAndStructs.h"

//Unreal Engine headers
#include "Components/ActorComponent.h"
#include "CoreMinimal.h"

//Generated header
#include "HLAReceiveComponent.generated.h"

//Forward declarations
class UHLAValue;
class UHLAInteractionData;
class UHLAObjectData;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAReceiveComponent, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FReceivedDirectedInteraction, UHLAInteractionData*, InteractionData);

/**
 * The HLAReceiveComponent handles basic receiving HLA functionality.
 * It should be attached to actors where receiving HLA is desired.
 */
UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "HLA Receive Component"))
class DISRUNTIME_API UHLAReceiveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/**
	 * Called after a directed interaction is received by the component.
	 * Passes a struct containing the interaction class name and interaction parameter data that was received as parameters.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Receive Component|Event")
	FReceivedDirectedInteraction OnReceivedDirectedInteraction;

	// Sets default values for this component's properties
	UHLAReceiveComponent();

	virtual void InitializeComponent() override;

	/**
	 * Dispatcher passthrough for handling interactions directed to this object.
	 * @param DirectedInteraction The directed interaction.
	 */
	UFUNCTION()
	void HandleDirectedInteraction(UHLAInteractionData* DirectedInteraction);

	/**
	* Gets the HLA Object Instance Name represented by this receive component.
	 * @return The HLA Object Instance Name.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Receive Component")
	FString GetObjectInstanceName();

	/**
	 * Gets the HLA Object Data representing this receive component.
	 * @return The HLA Object Data.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Receive Component")
	UHLAObjectData* GetHLAObjectData();

	/** The object instance of the generated HLA Object class that represents this HLA Object */
	UPROPERTY()
	TObjectPtr<UHLAObjectData> HlaObjectData;

protected:
	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/**
	 * Destroys the actor owning this component.
	 */
	UFUNCTION()
	void HandleObjectRemoved();
};
