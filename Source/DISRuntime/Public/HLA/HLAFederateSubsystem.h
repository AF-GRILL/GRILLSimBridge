// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/TypeDefs.h>

#include "CoreMinimal.h"
#include "DISRuntime.h"
#include "HLATypeRegistryDefs.h"
#include "HLAMapHandleHashing.h"
#include "HLAEnumsAndStructs.h"
#include "HLAFederateSubsystem.generated.h"

//Forward declarations
class UHLARTISubsystem;
class HLAFomManager;
class HLATypeDecoder;
class UHLAValue;

DECLARE_LOG_CATEGORY_EXTERN(LogFederateSubsystem, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FReceivedInteraction, FInteractionData, InteractionData);

USTRUCT()
struct FInitialHLAConditions
{
	GENERATED_BODY()

	TSharedPtr<rti1516_2025::ObjectInstanceHandle> HlaObjectInstanceHandle;

	UPROPERTY()
	bool SpawnedFromNetwork = false;

	FInitialHLAConditions() = default;

	FInitialHLAConditions(const TSharedPtr<rti1516_2025::ObjectInstanceHandle>& InHandle, bool bInSpawnedFromNetwork)
		: HlaObjectInstanceHandle(InHandle), SpawnedFromNetwork(bInSpawnedFromNetwork) {}
};

/**
 *
 */
UCLASS(meta = (BlueprintSpawnableComponent))
class DISRUNTIME_API UHLAFederateSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// Begin USubsystem
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;
	void OnWorldBeginPlay(UWorld& InWorld) override;
	// End USubsystem/**

	void Tick(float DeltaTime);

	/**
	 * Called after an interaction is received that is not targeted toward an HLA object.
	 * Passes a struct containing the interaction class name and interaction parameter data that was received as parameters.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Federate Subsystem")
	FReceivedInteraction OnReceivedInteraction;

	void EnqueueGameThreadWork(TFunction<void()> Work);

	void AddObjectHandleActorMapping(FString RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor, TArray<FString> AttributesToSubscribeTo);
	void AddInteractionParameterMapping(FString InteractionClassName, TArray<FString> ParametersToHandle);
	void HandleAttributeUpdate(const rti1516_2025::ObjectInstanceHandle& ObjectToUpdate, const rti1516_2025::AttributeHandle& AttributeToUpdate, const rti1516_2025::VariableLengthData& UpdatedValue);
	void HandleAttributeUpdates(const rti1516_2025::ObjectInstanceHandle& ObjectToUpdate, const rti1516_2025::AttributeHandleValueMap& attributeValues);
	void ProvideAttributeValueUpdate(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes);
	void ReceiveInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	void ReceiveDirectedInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	void SpawnNewHLAEntity(const rti1516_2025::ObjectInstanceHandle& NewObjectInstance, const rti1516_2025::ObjectClassHandle& ObjectClass, std::wstring ObjectInstanceName);
	bool AddHLAEntityToMap(const rti1516_2025::ObjectInstanceHandle& NewObjectInstanceHandle, AActor* NewActor, FString NewObjectInstanceName);
	void RemoveObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstanceToRemove);
	bool RemoveHLAEntityFromMap(const rti1516_2025::ObjectInstanceHandle& ObjectInstanceToRemove);

	TMap<AActor*, FInitialHLAConditions> InitialEntityConditions;

	TMap<rti1516_2025::ObjectClassHandle, TSoftClassPtr<AActor>> ObjectHandleClassMap;
	TMap<rti1516_2025::ObjectInstanceHandle, AActor*> ObjectInstanceActorMap;
	bool FederateConnected = false;

protected:
	UFUNCTION()
	void HandleOnHLAEntityDestroyed(AActor* DestroyedActor);

private:
	UFUNCTION()
	void HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed);

	TMap<FString, UHLAValue*> DecodeInteractionParameters(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues);

	TMap<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandleSet> ObjectAttributeHandleSetMap;
	TMap<TPair<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandle>, HLAObjectAttribute> AttributeHandleMap;
	TMap<rti1516_2025::InteractionClassHandle, HLAInteraction> InteractionHandleMap;
	TMap<TPair<rti1516_2025::InteractionClassHandle, rti1516_2025::ParameterHandle>, HLAInteractionParameter> ParameterHandleMap;

	UWorld* WorldRef;
	UHLARTISubsystem* RtiSubsystem;
	HLAFomManager* FomManager;

	TQueue<TFunction<void()>, EQueueMode::Mpsc> PendingGameThreadWork;
};
