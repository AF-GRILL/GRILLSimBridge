// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project includes
#include "HLAEnumsAndStructs.h"

//Unreal Engine includes
#include "Components/ActorComponent.h"
#include "CoreMinimal.h"

//Generated header
#include "HLAReceiveComponent.generated.h"

//Forward declarations
class UHLAValue;
class UHLAInteractionData;
class UHLAObjectData;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAReceiveComponent, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FReceivedAttributeUpdate, const FHLAPropertyDataWithDataType&, AttributeData);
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
	 * Called after an attribute update is received by the component.
	 * Passes the attribute name, value, and attribute data type that was received as parameters.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Receive Component|Event")
	FReceivedAttributeUpdate OnReceivedAttributeUpdate;

	/**
	 * Called after a directed interaction is received by the component.
	 * Passes a struct containing the interaction class name and interaction parameter data that was received as parameters.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Receive Component|Event")
	FReceivedDirectedInteraction OnReceivedDirectedInteraction;

	// Sets default values for this component's properties
	UHLAReceiveComponent();

	virtual void InitializeComponent() override;

	/// <summary>
	/// Dispatcher passthrough for handling attribute updates.
	/// </summary>
	/// <param name="AttributeData">The attributes that were updated.</param>
	UFUNCTION()
	void HandleAttributeUpdate(const FHLAPropertyDataWithDataType& AttributeData);
	/// <summary>
	/// Dispatcher passthrough for handling interactions directed to this object.
	/// </summary>
	/// <param name="DirectedInteraction">The directed interaction.</param>
	UFUNCTION()
	void HandleDirectedInteraction(UHLAInteractionData* DirectedInteraction);

	/// <summary>
	/// Gets the HLA Object Instance Name represented by this receive component.
	/// </summary>
	/// <returns>The HLA Object Instance Name.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|HLA Receive Component")
	FString GetObjectInstanceName();

	/** The object instance of the generated HLA Object class that represents this HLA Object */
	UPROPERTY()
	TObjectPtr<UHLAObjectData> HlaObjectData;

protected:
	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/// <summary>
	/// Destroys the actor owning this component.
	/// </summary>
	UFUNCTION()
	void HandleObjectRemoved();
};
