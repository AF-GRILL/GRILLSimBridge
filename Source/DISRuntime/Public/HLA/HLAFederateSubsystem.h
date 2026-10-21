// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include <RTI/TypeDefs.h>
#include "HLATypeRegistryDefs.h"
#include "HLAMapHandleHashing.h"
#include "HLA/HLASubscriptionMappings.h"
#include "HLAFederateSubsystem.generated.h"

//Forward declarations
class UHLARTISubsystem;
class HLAFomManager;
class HLATypeDecoder;
class UHLAValue;
class UHLAObjectClassData;
class UHLAInteractionClassData;

DECLARE_LOG_CATEGORY_EXTERN(LogFederateSubsystem, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FReceivedInteraction, UHLAInteractionClassData*, InteractionReceived);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FObjectDiscovered, UHLAObjectClassData*, DiscoveredObject);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHLAFederateReadyChanged, bool, FederateReady);

USTRUCT()
struct FInitialHLAConditions
{
	GENERATED_BODY()

	UPROPERTY()
	bool SpawnedFromNetwork = false;

	TWeakObjectPtr<UHLAObjectClassData> ObjectClassData;

	FInitialHLAConditions() = default;

	FInitialHLAConditions(bool bInSpawnedFromNetwork, TWeakObjectPtr<UHLAObjectClassData> InObjectClassData)
		: SpawnedFromNetwork(bInSpawnedFromNetwork), ObjectClassData(InObjectClassData)
	{}
};

class FHLAGameThreadQueue
{
public:
	void Enqueue(TFunction<void()> Work) { Queue.Enqueue(MoveTemp(Work)); }

	// Game thread only
	void Drain(double BudgetSeconds)
	{
		const double End = FPlatformTime::Seconds() + BudgetSeconds;
		TFunction<void()> Work;
		while (FPlatformTime::Seconds() < End && Queue.Dequeue(Work))
		{
			Work();
		}
	}

	void Empty() { Queue.Empty(); }

private:
	TQueue<TFunction<void()>, EQueueMode::Mpsc> Queue;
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
	void OnWorldEndPlay(UWorld& InWorld) override;
	// End USubsystem/**

	void Tick(float DeltaTime);

	/**
	 * Called after an interaction is received that is not targeted toward an HLA object.
	 * Passes a struct containing the interaction class name and interaction parameter data that was received as parameters.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Federate Subsystem")
	FReceivedInteraction OnReceivedInteraction;
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Federate Subsystem")
	FObjectDiscovered OnObjectDiscovered;
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Federate Subsystem")
	FHLAFederateReadyChanged OnFederateReadyChanged;

	TSharedRef<FHLAGameThreadQueue> GetWorkQueue() const { return WorkQueue; }

	void RtiConnectionLost(FString ErrorMessage);
	void FederateResigned(FString ResignationReason);
	void AddAndSubscribeToObjectClass(FHLAObjectSubscription ObjectToSubscribeTo);
	void AddAndSubscribeToInteractionClass(FHLAInteractionSubscription InteractionToSubscribeTo);
	void HandleAttributeUpdates(const rti1516_2025::ObjectInstanceHandle& ObjectToUpdate, const rti1516_2025::AttributeHandleValueMap& attributeValues);
	void ProvideAttributeValueUpdate(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes);
	void ReceiveInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	void ReceiveDirectedInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	void HandleNewHLAEntity(const rti1516_2025::ObjectInstanceHandle& NewObjectInstance, const rti1516_2025::ObjectClassHandle& ObjectClass, FString ObjectInstanceName);
	void RemoveObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstanceToRemove);
	UHLAObjectClassData* CreateObjectClassData(TSubclassOf<UHLAObjectClassData> ObjectClass, const rti1516_2025::ObjectInstanceHandle& NewObjectInstance, const rti1516_2025::ObjectClassHandle& ClassHandle, const FString& InstanceName);
	UHLAInteractionClassData* CreateInteractionClassData(TSubclassOf<UHLAInteractionClassData> ObjectClass, const rti1516_2025::InteractionClassHandle& ClassHandle, const rti1516_2025::ParameterHandleValueMap& ParameterValues);

	UFUNCTION(BlueprintCallable, Category = "HLA", meta = (DeterminesOutputType = "ObjectClass"))
	UHLAObjectClassData* RegisterOwnedObject(TSubclassOf<UHLAObjectClassData> ObjectClass, const TArray<FString>& AttributesToPublish);
	void ReleaseOwnedObject(UHLAObjectClassData* Data);

	UFUNCTION(BlueprintCallable, Category = "HLA", meta = (DeterminesOutputType = "InteractionClass"))
	UHLAInteractionClassData* CreateInteraction(TSubclassOf<UHLAInteractionClassData> InteractionClass);

	bool IsFederateReady() const { return FederateReady; }

	TMap<TWeakObjectPtr<AActor>, FInitialHLAConditions> InitialEntityConditions;

private:
	UFUNCTION()
	void HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed);
	void ClearObjectClassDataMap();
	void SpawnNewHLAObject(UHLAObjectClassData* ObjectClassData);

	TMap<rti1516_2025::ObjectClassHandle, TSoftClassPtr<AActor>> SubscribedObjectHandleClassMap;
	TMap<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandleSet> SubscribedObjectAttributeHandleSetMap;
	TMap<TPair<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandle>, HLAObjectAttribute> SubscribedAttributeHandleMap;
	TMap<rti1516_2025::ObjectInstanceHandle, TObjectPtr<UHLAObjectClassData>> ObjectInstanceClassDataMap;
	TMap<rti1516_2025::ObjectClassHandle, UClass*> ObjectHandleUClassMap;

	TSet<rti1516_2025::InteractionClassHandle> SubscribedInteractionHandleSet;
	TMap<TPair<rti1516_2025::InteractionClassHandle, rti1516_2025::ParameterHandle>, HLAInteractionParameter> ParameterHandleMap;
	TMap<rti1516_2025::InteractionClassHandle, UClass*> InteractionHandleUClassMap;

	//A TSet that tracks the UHLAObjectClassData objects for garbage collection
	UPROPERTY()
	TSet<TObjectPtr<UHLAObjectClassData>> ObjectInstanceClassDataSet;

	UPROPERTY()
	TObjectPtr<UHLARTISubsystem> RtiSubsystem;
	HLAFomManager* FomManager;

	TSharedRef<FHLAGameThreadQueue> WorkQueue = MakeShared<FHLAGameThreadQueue>();

	bool FederateReady = false;
};
