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

/// <summary>
/// Class that contains a TQueue of TFunctions that need to be executed. On executing, the function is removed from the queue.
/// </summary>
class FHLAGameThreadQueue
{
public:
	/// <summary>
	/// Adds a new TFunction into the queue.
	/// </summary>
	/// <param name="Work">The new TFunction to add to the queue.</param>
	void Enqueue(TFunction<void()> Work) { Queue.Enqueue(MoveTemp(Work)); }

	/// <summary>
	/// Dequeues items from the tail of the queue for a set amount of time and runs them. 
	/// The function returns when either all items in the queue are finished or if the function's max alloted time is reached.
	/// </summary>
	/// <param name="BudgetSeconds">The max amount of time in seconds to give this function to run.</param>
	void Drain(double BudgetSeconds)
	{
		const double End = FPlatformTime::Seconds() + BudgetSeconds;
		TFunction<void()> Work;
		while (FPlatformTime::Seconds() < End && Queue.Dequeue(Work))
		{
			Work();
		}
	}

	/// <summary>
	/// Clears the queue.
	/// </summary>
	void Empty() { Queue.Empty(); }

private:
	TQueue<TFunction<void()>, EQueueMode::Mpsc> Queue;
};

/// <summary>
/// A WorldSubsystem that ports the Federate Ambassador callbacks into Unreal Engine.
/// </summary>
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
	/**
	 * Called after a new object is discovered and created by the Federate Subsystem.
	 * Passes the HLAObjectClassData UObject that handles all info pertaining to the new object.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Federate Subsystem")
	FObjectDiscovered OnObjectDiscovered;
	/**
	 * Called after the Federate Subsystem joins or leaves a Federate Execution. If joining a Federate Execution, all subsystem maps and parameters have been set up at this point.
	 * Passes a boolean containing whether or not the subsystem is ready.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Federate Subsystem")
	FHLAFederateReadyChanged OnFederateReadyChanged;

	/// <summary>
	/// Gets the queue of work that this subsystem still has to work through.
	/// </summary>
	/// <returns>A TSharedRef to the queue.</returns>
	TSharedRef<FHLAGameThreadQueue> GetWorkQueue() const { return WorkQueue; }

	/// <summary>
	/// Handles the Federate Ambassador callback for when communication with the RTI is lost (IEEE 1516.1-2025 Section 4.4).
	/// </summary>
	/// <param name="ErrorMessage">The error message associated with the disconnect.</param>
	void RtiConnectionLost(FString ErrorMessage);
	/// <summary>
	/// Handles the Federate Ambassador callback for when this federate is resigned from the RTI (IEEE 1516.1-2025 Section 4.13).
	/// </summary>
	/// <param name="ResignationReason">The message associated with the resignation.</param>
	void FederateResigned(FString ResignationReason);
	/// <summary>
	/// Subscribes to the given HLA Object Class and its specified attributes and adds them to the appropriate maps for tracking and reference.
	/// </summary>
	/// <param name="ObjectToSubscribeTo">The HLA Object Class data.</param>
	void AddAndSubscribeToObjectClass(FHLAObjectSubscription ObjectToSubscribeTo);
	/// <summary>
	/// Subscribes to the given HLA Interaction Class and its specified parameters and adds them to the appropriate maps for tracking and reference.
	/// </summary>
	/// <param name="InteractionToSubscribeTo">The HLA Interaction data.</param>
	void AddAndSubscribeToInteractionClass(FHLAInteractionSubscription InteractionToSubscribeTo);
	/// <summary>
	/// Handles the Federate Ambassador callback for reflecting attribute values (IEEE 1516.1-2025 Section 4.13).
	/// Decodes the provided attribute values and forwards them to the data class of the provided object.
	/// </summary>
	/// <param name="ObjectToUpdate">The object that the attributes belong to.</param>
	/// <param name="attributeValues">The list of attributes that were updated.</param>
	void HandleAttributeUpdates(const rti1516_2025::ObjectInstanceHandle& ObjectToUpdate, const rti1516_2025::AttributeHandleValueMap& attributeValues);
	/// <summary>
	/// Handles the Federate Ambassador callback for providing attribute values to requesting federates (IEEE 1516.1-2025 Section 6.22).
	/// Queries the data class associated with the given object instance handle for the most recent values associated with the requested attributes.
	/// </summary>
	/// <param name="ObjectInstance">The object to request the attribute data from.</param>
	/// <param name="Attributes">The attributes to get the most recent data of.</param>
	void ProvideAttributeValueUpdate(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes);
	/// <summary>
	/// Handles the Federate Ambassador callback for receiving an HLA Interaction (IEEE 1516.1-2025 Section 6.13).
	/// Looks up the interaction data class assocated with the given interaction class, creates it, and forwards the parameter values to it.
	/// Broadcasts OnReceivedInteraction with the created interaction data class.
	/// </summary>
	/// <param name="InteractionClass">The interaction class that was received.</param>
	/// <param name="ParameterValues">The parameters values of the interaction.</param>
	void ReceiveInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	/// <summary>
	/// Handles the Federate Ambassador callback for receiving a directed HLA Interaction (IEEE 1516.1-2025 Section 6.15).
	/// Looks up the object data class associated with the given object instance handle.
	/// Looks up the interaction data class assocated with the given interaction class, creates it, and forwards the parameter values to it.
	/// Broadcasts OnReceivedDirectedInteraction on the found object data class with the created interaction data class.
	/// </summary>
	/// <param name="InteractionClass">The interaction class that was received.</param>
	/// <param name="ObjectInstance">The object instance that the interaction is directed to.</param>
	/// <param name="ParameterValues">The parameter values of the interaction.</param>
	void ReceiveDirectedInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ObjectInstanceHandle& ObjectInstance,
		const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	/// <summary>
	/// Handles the Federate Ambassador callback for discovering a new object instance (IEEE 1516.1-2025 Section 6.9).
	/// Looks up the object class data associated with the given object class, creates it, and also attempts to spawn an Unreal Engine actor for the class if there is one associated with it.
	/// </summary>
	/// <param name="NewObjectInstance">The handle for the newly discovered object instance.</param>
	/// <param name="ObjectClass">The class handle of the object.</param>
	/// <param name="ObjectInstanceName">The name of the newly discovered object instance.</param>
	void HandleNewHLAEntity(const rti1516_2025::ObjectInstanceHandle& NewObjectInstance, const rti1516_2025::ObjectClassHandle& ObjectClass, FString ObjectInstanceName);
	/// <summary>
	/// Handles the Federate Ambassador callback for removing an object instance (IEEE 1516.1-2025 Section 6.17).
	/// Locates the object class for the given object instance handle and removes it from all tracking maps.
	/// </summary>
	/// <param name="ObjectInstanceToRemove">The handle for the object that is being removed.</param>
	void RemoveObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstanceToRemove);
	/// <summary>
	/// Creates a UHLAObjectClassData for the given object class, initializes its fields with the given handles, and adds the created class to tracking maps.
	/// </summary>
	/// <param name="ObjectClass">The UHLAObjectClassData class to create.</param>
	/// <param name="NewObjectInstance">The object instance handle assocated with the object the class represents.</param>
	/// <param name="ClassHandle">The object class handle associated with the class.</param>
	/// <param name="InstanceName">The name of the object that the class represents.</param>
	/// <returns>The created UHLAObjectClassData class.</returns>
	UHLAObjectClassData* CreateObjectClassData(TSubclassOf<UHLAObjectClassData> ObjectClass, const rti1516_2025::ObjectInstanceHandle& NewObjectInstance,
		const rti1516_2025::ObjectClassHandle& ClassHandle, const FString& InstanceName);
	/// <summary>
	/// Creates a UHLAInteractionClassData for the given interaction class, initializes its fields with the given handles, and adds the created class to tracking maps.
	/// </summary>
	/// <param name="InteractionClass">The UHLAInteractionClassData class to create.</param>
	/// <param name="ClassHandle">The interaction class handle associated with the class.</param>
	/// <param name="ParameterValues">The values of the interaction's parameters.</param>
	/// <returns>The created UHLAInteractionClassData class.</returns>
	UHLAInteractionClassData* CreateInteractionClassData(TSubclassOf<UHLAInteractionClassData> InteractionClass, const rti1516_2025::InteractionClassHandle& ClassHandle,
		const rti1516_2025::ParameterHandleValueMap& ParameterValues);

	/// <summary>
	/// Creates an object for the given object class and adds it to the required tracking maps. 
	/// Looks up handles and names based on the given class and tells the RTI that this sim will be publishing the object with the provided attributes.
	/// Primary purpose is to create an object owned by this sim. Just creates the class, does not send it.
	/// </summary>
	/// <param name="ObjectClass">The UHLAObjectClassData class to create.</param>
	/// <param name="AttributesToPublish">The attributes of the obect class that will be published for it.</param>
	/// <returns>The created UHLAObjectClassData class.</returns>
	UFUNCTION(BlueprintCallable, Category = "HLA", meta = (DeterminesOutputType = "ObjectClass"))
	UHLAObjectClassData* RegisterOwnedObject(TSubclassOf<UHLAObjectClassData> ObjectClass, const TArray<FString>& AttributesToPublish);
	/// <summary>
	/// Informs the RTI that the given UHLAObjectClassData is to be deleted. Also removed the class from all tracking maps.
	/// </summary>
	/// <param name="ObjectToRelease">The UHLAObjectClassData class data to remove.</param>
	void ReleaseOwnedObject(UHLAObjectClassData* ObjectToRelease);

	/// <summary>
	/// Creates an interaction for the given interaction class and adds it to the required tracking maps. Looks up handles and names based on the given class.
	/// Primary purpose is to create an interaction that originated from this sim. Just creates the class, does not send it.
	/// </summary>
	/// <param name="InteractionClass">The UHLAInteractionClassData class to create.</param>
	/// <returns>The created UHLAInteractionClassData class.</returns>
	UFUNCTION(BlueprintCallable, Category = "HLA", meta = (DeterminesOutputType = "InteractionClass"))
	UHLAInteractionClassData* CreateInteraction(TSubclassOf<UHLAInteractionClassData> InteractionClass);

	/// <summary>
	/// Gets whether or not this federate has been initialized.
	/// </summary>
	/// <returns>Whether or not this federate has been initialized.</returns>
	bool IsFederateReady() const { return FederateReady; }

	TMap<TWeakObjectPtr<AActor>, FInitialHLAConditions> InitialEntityConditions;

private:
	/// <summary>
	/// Handles initializing tracking and lookup maps when a federation execution is joined.
	/// Clears and empties all maps when a federation execution is left.
	/// </summary>
	/// <param name="InFederationExecution">Whether or not a federation execution was joined.</param>
	/// <param name="FederateNameUsed">The name of this federate that was used when joining the federation execution.</param>
	UFUNCTION()
	void HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed);
	/// <summary>
	/// Removes all object instances from the tracking maps and broadcasts their OnObjectRemoved event.
	/// </summary>
	void ClearObjectClassDataMap();
	/// <summary>
	/// Spawns a new Actor based on the given object class data if it has an association.
	/// </summary>
	/// <param name="ObjectClassData">The UHLAObjectClassData class to spawn an Actor for.</param>
	void SpawnNewHLAObject(UHLAObjectClassData* ObjectClassData);

	/** Keyed off object class handles and points to their associated Unreal Engine actor. */
	TMap<rti1516_2025::ObjectClassHandle, TSoftClassPtr<AActor>> SubscribedObjectHandleClassMap;
	/** Keyed off object class handles and points to their attribute handles. */
	TMap<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandleSet> SubscribedObjectAttributeHandleSetMap;
	/** Keyed off object class handles and points to their UHLAObjectClassData class representation. */
	TMap<rti1516_2025::ObjectClassHandle, TSubclassOf<UHLAObjectClassData>> ObjectHandleUClassMap;
	/** Keyed off a pair of object class handles and attribute handles and points to their attribute data that is held in the HLA Registry. Prevents having to repeat registry lookups. */
	TMap<TPair<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandle>, HLAObjectAttribute> SubscribedAttributeHandleMap;
	/** Keyed off object instance handles and points to their associated UHLAObjectClassData class. */
	TMap<rti1516_2025::ObjectInstanceHandle, TObjectPtr<UHLAObjectClassData>> ObjectInstanceClassDataMap;

	/** All interaction class handles that are subscribed to by this federate. */
	TSet<rti1516_2025::InteractionClassHandle> SubscribedInteractionHandleSet;
	/** Keyed off a pair of interaction class handles and parameter handles and points to their parameter data that is held in the HLA Registry. Prevents having to repeat registry lookups. */
	TMap<TPair<rti1516_2025::InteractionClassHandle, rti1516_2025::ParameterHandle>, HLAInteractionParameter> ParameterHandleMap;
	/** Keyed off interaction class handles and points to their UHLAInteractionClassData class representation. */
	TMap<rti1516_2025::InteractionClassHandle, TSubclassOf<UHLAInteractionClassData>> InteractionHandleUClassMap;

	//A TSet that tracks the UHLAObjectClassData objects for garbage collection
	UPROPERTY()
	TSet<TObjectPtr<UHLAObjectClassData>> ObjectInstanceClassDataSet;

	UPROPERTY()
	TObjectPtr<UHLARTISubsystem> RtiSubsystem;
	HLAFomManager* FomManager;

	TSharedRef<FHLAGameThreadQueue> WorkQueue = MakeShared<FHLAGameThreadQueue>();

	bool FederateReady = false;
};
