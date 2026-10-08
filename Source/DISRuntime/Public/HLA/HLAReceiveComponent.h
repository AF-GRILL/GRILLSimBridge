// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HLAEnumsAndStructs.h"
#include "HLAReceiveComponent.generated.h"

//Forward declarations
class UHLAValue;
class UHLAInteractionData;
class UHLAObjectClassData;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAReceiveComponent, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FReceivedAttributeUpdate, FString, AttributeName, FString, AttributeDataType, UHLAValue*, AttributeData);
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
	// Sets default values for this component's properties
	UHLAReceiveComponent();

	virtual void InitializeComponent() override;

	UFUNCTION()
	void HandleAttributeUpdate(const FString& AttributeName, const FString& AttributeDataType, UHLAValue* DecodedValue);
	UFUNCTION()
	void HandleDirectedInteraction(UHLAInteractionData* DirectedInteraction);

	/**
	 * Called after an attribute update is received by the component.
	 * Passes the attribute name and attribute data that was received as parameters.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Receive Component|Event")
	FReceivedAttributeUpdate OnReceivedAttributeUpdate;

	/**
	 * Called after a directed interaction is received by the component.
	 * Passes a struct containing the interaction class name and interaction parameter data that was received as parameters.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Receive Component|Event")
	FReceivedDirectedInteraction OnReceivedDirectedInteraction;

	UPROPERTY()
	TObjectPtr<UHLAObjectClassData> HlaObjectData;

	/**
	 * Whether or not the associated entity was spawned by the network or not.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Receive Component|HLA Info")
	bool SpawnedFromNetwork = false;

protected:
	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleObjectRemoved();
};
