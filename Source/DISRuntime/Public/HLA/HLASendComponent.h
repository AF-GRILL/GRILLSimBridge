// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include <RTI/TypeDefs.h>
#include "Components/ActorComponent.h"
#include "HLAMapHandleHashing.h"
#include "HLAEnumsAndStructs.h"
#include "HLATypeRegistryDefs.h"
#include "HLASendComponent.generated.h"

//Forward declarations
class UHLARTISubsystem;
class UHLAFederateSubsystem;
class UHLAObjectClassData;
class HLAFomManager;

DECLARE_LOG_CATEGORY_EXTERN(LogHLASendComponent, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FFederationJoinedUpdated);

/**
 * The HLASendComponent handles basic sending HLA functionality.
 * It should be attached to actors where sending HLA is desired.
 */
UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "HLA Send Component"))
class DISRUNTIME_API UHLASendComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Send Component|Event")
	FFederationJoinedUpdated OnFederationJoined;

	// Sets default values for this component's properties
	UHLASendComponent();

	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|HLA Send Component")
	void UpdateAttributeValues(TArray<FAttributeData> AttributesToUpdate);

	void ProvideAttributeValueUpdates(const rti1516_2025::AttributeHandleSet& Attributes);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Send Component|HLA Settings",
		meta = (Tooltip = "The full FOM class name for this HLA Object. Example object name: HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human"))
	FString ObjectClassName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Send Component|HLA Settings",
		meta = (Tooltip = "The FOM attributes of the given class name for this HLA Object to publish. Example attribute types: Health, Marking, Spatial"))
	TArray<FString> AttributesToPublish;

	UPROPERTY()
	TObjectPtr<UHLAObjectClassData> HlaObjectData;
	TUniquePtr<rti1516_2025::ObjectInstanceHandle> HlaObjectInstanceHandle;

protected:
	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleFederateReadyChanged(bool FederateReady);

	HLAFomManager* FomManager;
	UPROPERTY()
	TObjectPtr<UHLARTISubsystem> RtiSubsystem;
	UPROPERTY()
	TObjectPtr<UHLAFederateSubsystem> FederateSubsystem;
	TMap<FString, rti1516_2025::AttributeHandle> AttributeNameToHandleMap;
	TMap<FString, HLAObjectAttribute> AttributeNameToDataMap;
	TMap<rti1516_2025::AttributeHandle, rti1516_2025::VariableLengthData> MostRecentAttributeValues;
};
