// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAInteractionData.h"
#include "HLAMapHandleHashing.h"
#include "HLATypeRegistryDefs.h"
#include "HLASubscriptionMappings.h"

//Unreal Engine headers
#include "Containers/Queue.h"
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

//Third party headers
#include <RTI/TypeDefs.h>

//Generated header
#include "HLAFederateSubsystem.generated.h"

//Forward declarations
class UHLARTISubsystem;
class HLAFomManager;
class HLATypeDecoder;
class UHLAValue;
class UHLAObjectData;

DECLARE_LOG_CATEGORY_EXTERN(LogFederateSubsystem, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FObjectDiscovered, UHLAObjectData*, DiscoveredObject);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHLAFederateReadyChanged, bool, FederateReady);

USTRUCT()
struct FInitialHLAConditions
{
	GENERATED_BODY()

	TWeakObjectPtr<UHLAObjectData> ObjectClassData;

	FInitialHLAConditions() = default;

	FInitialHLAConditions(TWeakObjectPtr<UHLAObjectData> InObjectClassData)
		: ObjectClassData(InObjectClassData)
	{}
};

struct FParameterHandleInfo
{
public:
	HLAInteractionParameter* GetParameterData(rti1516_2025::ParameterHandle Handle)
	{
		return ParameterHandleMap.Find(Handle);
	}

	TMap<rti1516_2025::ParameterHandle, HLAInteractionParameter> GetParameterHandleMap()
	{
		return ParameterHandleMap;
	}

	rti1516_2025::ParameterHandleSet GetParameterHandleSet()
	{
		return HandleSet;
	}

	void AddNewParameter(rti1516_2025::ParameterHandle NewHandle, HLAInteractionParameter NewData)
	{
		ParameterHandleMap.Add(NewHandle, NewData);
		HandleSet.insert(NewHandle);
	}

private:
	rti1516_2025::ParameterHandleSet HandleSet;
	TMap<rti1516_2025::ParameterHandle, HLAInteractionParameter> ParameterHandleMap;
};

struct FAttributeHandleInfo
{
public:
	HLAObjectAttribute* GetAttributeData(rti1516_2025::AttributeHandle Handle)
	{
		return AttributeHandleMap.Find(Handle);
	}

	TMap<rti1516_2025::AttributeHandle, HLAObjectAttribute> GetAttributeHandleMap()
	{
		return AttributeHandleMap;
	}

	rti1516_2025::AttributeHandleSet GetAttributeHandleSet()
	{
		return HandleSet;
	}

	void AddNewAttribute(rti1516_2025::AttributeHandle NewHandle, HLAObjectAttribute NewData)
	{
		AttributeHandleMap.Add(NewHandle, NewData);
		HandleSet.insert(NewHandle);
	}

private:
	rti1516_2025::AttributeHandleSet HandleSet;
	TMap<rti1516_2025::AttributeHandle, HLAObjectAttribute> AttributeHandleMap;
};

/**
 * Class that contains a TQueue of TFunctions that need to be executed. On executing, the function is removed from the queue.
 */
class FHLAGameThreadQueue
{
public:
	/**
	 * Adds a new TFunction into the queue.
	 * @param Work The new TFunction to add to the queue.
	 */
	void Enqueue(TFunction<void()> Work) { Queue.Enqueue(MoveTemp(Work)); }

	/**
	 * Dequeues items from the tail of the queue for a set amount of time and runs them.
	 * The function returns when either all items in the queue are finished or if the function's max alloted time is reached.
	 * @param BudgetSeconds The max amount of time in seconds to give this function to run.
	 */
	void Drain(double BudgetSeconds)
	{
		const double End = FPlatformTime::Seconds() + BudgetSeconds;
		TFunction<void()> Work;
		while (FPlatformTime::Seconds() < End && Queue.Dequeue(Work))
		{
			Work();
		}
	}

	/**
	 * Clears the queue.
	 */
	void Empty() { Queue.Empty(); }

private:
	TQueue<TFunction<void()>, EQueueMode::Mpsc> Queue;
};

/**
 * A WorldSubsystem that ports the Federate Ambassador callbacks into Unreal Engine.
 */
UCLASS(meta = (BlueprintSpawnableComponent))
class SIMBRIDGERUNTIME_API UHLAFederateSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// Begin USubsystem
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;
	void OnWorldBeginPlay(UWorld& InWorld) override;
	void OnWorldEndPlay(UWorld& InWorld) override;
	void Tick(float DeltaTime) override;
	TStatId GetStatId() const override;
	// End USubsystem/**

	/**
	 * Called after a new object is discovered and created by the Federate Subsystem.
	 * Passes the HLAObjectData UObject that handles all info pertaining to the new object.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL SimBridge|HLA|Federate Subsystem|Events")
	FObjectDiscovered OnObjectDiscovered;
	/**
	 * Called after the Federate Subsystem joins or leaves a Federate Execution. If joining a Federate Execution, all subsystem maps and parameters have been set up at this point.
	 * Passes a boolean containing whether or not the subsystem is ready.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL SimBridge|HLA|Federate Subsystem|Events")
	FHLAFederateReadyChanged OnFederateReadyChanged;

	/**
	 * Gets the queue of work that this subsystem still has to work through.
	 * @return A TSharedRef to the queue.
	 */
	TSharedRef<FHLAGameThreadQueue> GetWorkQueue() const { return WorkQueue; }

	/**
	 * Handles the Federate Ambassador callback for when communication with the RTI is lost (IEEE 1516.1-2025 Section 4.4).
	 * @param ErrorMessage The error message associated with the disconnect.
	 */
	void RtiConnectionLost(FString ErrorMessage);
	/**
	 * Handles the Federate Ambassador callback for when this federate is resigned from the RTI (IEEE 1516.1-2025 Section 4.13).
	 * @param ResignationReason The message associated with the resignation.
	 */
	void FederateResigned(FString ResignationReason);
	/**
	 * Subscribes to the given HLA Object Class and its specified attributes and adds them to the appropriate maps for tracking and reference.
	 * @param ObjectToSubscribeTo The HLA Object Class data.
	 */
	void AddAndSubscribeToObjectClass(FHLAObjectSubscription ObjectToSubscribeTo);
	/**
	 * Subscribes to the given HLA Interaction Class and its specified parameters and adds them to the appropriate maps for tracking and reference.
	 * @param InteractionToSubscribeTo The HLA Interaction data.
	 */
	void AddAndSubscribeToInteractionClass(FHLAInteractionSubscription InteractionToSubscribeTo);
	/**
	 * Handles the Federate Ambassador callback for reflecting attribute values (IEEE 1516.1-2025 Section 6.11).
	 * Decodes the provided attribute values and forwards them to the data class of the provided object.
	 * @param ObjectToUpdate The object that the attributes belong to.
	 * @param attributeValues The list of attributes that were updated.
	 */
	void HandleAttributeUpdates(const rti1516_2025::ObjectInstanceHandle& ObjectToUpdate, const rti1516_2025::AttributeHandleValueMap& attributeValues);
	/**
	 * Handles the Federate Ambassador callback for providing attribute values to requesting federates (IEEE 1516.1-2025 Section 6.22).
	 * Queries the data class associated with the given object instance handle for the most recent values associated with the requested attributes.
	 * @param ObjectInstance The object to request the attribute data from.
	 * @param Attributes The attributes to get the most recent data of.
	 */
	void ProvideAttributeValueUpdate(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes);
	/**
	 * Handles the Federate Ambassador callback for discovering a new object instance (IEEE 1516.1-2025 Section 6.9).
	 * Looks up the object class data associated with the given object class, creates it, and also attempts to spawn an Unreal Engine actor for the class if there is one associated with it.
	 * @param NewObjectInstance The handle for the newly discovered object instance.
	 * @param ObjectClass The class handle of the object.
	 * @param ObjectInstanceName The name of the newly discovered object instance.
	 */
	void HandleNewHLAEntity(const rti1516_2025::ObjectInstanceHandle& NewObjectInstance, const rti1516_2025::ObjectClassHandle& ObjectClass, FString ObjectInstanceName);
	/**
	 * Creates a UHLAObjectData for the given object class, initializes its fields with the given handles, and adds the created class to tracking maps.
	 * @param ObjectClass The UHLAObjectData class to create.
	 * @param NewObjectInstance The object instance handle assocated with the object the class represents.
	 * @param ClassHandle The object class handle associated with the class.
	 * @param InstanceName The name of the object that the class represents.
	 * @return The created UHLAObjectData class.
	 */
	UHLAObjectData* CreateObjectClassData(TSubclassOf<UHLAObjectData> ObjectClass, const rti1516_2025::ObjectInstanceHandle& NewObjectInstance,
		const rti1516_2025::ObjectClassHandle& ClassHandle, const FString& InstanceName);
	/**
	 * Creates an object for the given object class and adds it to the required tracking maps.
	 * Looks up handles and names based on the given class and tells the RTI that this sim will be publishing the object with the provided attributes.
	 * Primary purpose is to create an object owned by this sim. Just creates the class, does not send it.
	 * @param ObjectClass The UHLAObjectData class to create.
	 * @param AttributesToPublish The attributes of the obect class that will be published for it.
	 * @param DirectedInteractionsToSubscribeTo The interactions that will be directed to the obect class that should be subscribed to.
	 * @return The created UHLAObjectData class.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|HLA|Federate Subsystem", meta = (DeterminesOutputType = "ObjectClass"))
	UHLAObjectData* RegisterOwnedObject(TSubclassOf<UHLAObjectData> ObjectClass, const TArray<FString>& AttributesToPublish, const TArray<TSubclassOf<UHLAInteractionData>> DirectedInteractionsToSubscribeTo);
	/**
	 * Informs the RTI that the given UHLAObjectData is to be deleted. Also removed the class from all tracking maps.
	 * @param ObjectToRelease The UHLAObjectData class data to remove.
	 */
	void ReleaseOwnedObject(UHLAObjectData* ObjectToRelease);
	/**
	 * Handles the Federate Ambassador callback for removing an object instance (IEEE 1516.1-2025 Section 6.17).
	 * Locates the object class for the given object instance handle and removes it from all tracking maps.
	 * @param ObjectInstanceToRemove The handle for the object that is being removed.
	 */
	void RemoveObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstanceToRemove);
	
	/**
	 * Handles the Federate Ambassador callback for receiving an HLA Interaction (IEEE 1516.1-2025 Section 6.13).
	 * Looks up the interaction data class assocated with the given interaction class, creates it, and forwards the parameter values to it.
	 * Notifies all listeners that the interaction was received.
	 * @param InteractionClass The interaction class that was received.
	 * @param ParameterValues The parameters values of the interaction.
	 */
	void ReceiveInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	/**
	 * Handles the Federate Ambassador callback for receiving a directed HLA Interaction (IEEE 1516.1-2025 Section 6.15).
	 * Looks up the object data class associated with the given object instance handle.
	 * Looks up the interaction data class assocated with the given interaction class, creates it, and forwards the parameter values to it.
	 * Notifies bound events on the object that the directed interaction was received.
	 * @param InteractionClass The interaction class that was received.
	 * @param ObjectInstance The object instance that the interaction is directed to.
	 * @param ParameterValues The parameter values of the interaction.
	 */
	void ReceiveDirectedInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ObjectInstanceHandle& ObjectInstance,
		const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	/**
	 * Creates a UHLAInteractionData for the given interaction class, initializes its fields with the given handles, and adds the created class to tracking maps.
	 * @param InteractionClass The UHLAInteractionData class to create.
	 * @param ClassHandle The interaction class handle associated with the class.
	 * @param ParameterValues The values of the interaction's parameters.
	 * @return The created UHLAInteractionData class.
	 */
	UHLAInteractionData* CreateInteractionClassData(TSubclassOf<UHLAInteractionData> InteractionClass, const rti1516_2025::InteractionClassHandle& ClassHandle,
		const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	/**
	 * Creates an interaction for the given interaction class and adds it to the required tracking maps. Looks up handles and names based on the given class.
	 * Primary purpose is to create an interaction that originated from this sim. Just creates the class, does not send it.
	 * @param InteractionClass The UHLAInteractionData class to create.
	 * @return The created UHLAInteractionData class.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|HLA|Federate Subsystem", meta = (DeterminesOutputType = "InteractionClass"))
	UHLAInteractionData* CreateInteraction(TSubclassOf<UHLAInteractionData> InteractionClass);

	/**
	 * Gets whether or not this federate has been initialized.
	 * @return Whether or not this federate has been initialized.
	 */
	bool IsFederateReady() const { return FederateReady; }

	/**
	 * Binds an event to the reception of an interaction from the RTI of a given class type.
	 * @param InteractionClass The specific interaction class for this event to listen for.
	 * @param Handler The event to call when this interaction is received.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|HLA|Federate Subsystem")
	void BindToInteraction(TSubclassOf<UHLAInteractionData> InteractionClass, const FHLAInteractionHandler& Handler)
	{
		InteractionDispatcher.Bind(InteractionClass, Handler);
	}
	/**
	 * Unbinds an event from handling the reception of an interaction from the RTI of a given class type.
	 * @param InteractionClass The specific interaction class this event is listening for.
	 * @param Handler The event to unbind from.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|HLA|Federate Subsystem")
	void UnbindFromInteraction(TSubclassOf<UHLAInteractionData> InteractionClass, const FHLAInteractionHandler& Handler)
	{
		InteractionDispatcher.Unbind(InteractionClass, Handler);
	}

	TMap<TWeakObjectPtr<AActor>, FInitialHLAConditions> InitialEntityConditions;

private:
	/**
	 * Handles initializing tracking and lookup maps when a federation execution is joined.
	 * Clears and empties all maps when a federation execution is left.
	 * @param InFederationExecution Whether or not a federation execution was joined.
	 * @param FederateNameUsed The name of this federate that was used when joining the federation execution.
	 */
	UFUNCTION()
	void HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed);
	/**
	 * Removes all object instances from the tracking maps and broadcasts their OnObjectRemoved event.
	 */
	void ClearObjectClassDataMap();
	/**
	 * Spawns a new Actor based on the given object class data if it has an association.
	 * @param ObjectClassData The UHLAObjectData class to spawn an Actor for.
	 */
	void SpawnNewHLAObject(UHLAObjectData* ObjectClassData);

	/**
	 * Fills the SubscribedInteractionMap with data about the given interaction. Adds the interaction handle as a key and fills the value with the interaction's parameter data held in the HLA Registry.
	 * @param InteractionHandle The handle of the interaction to add to the map.
	 * @param InteractionClassName The full FOM name of the interaction to add to the map.
	 * @returns Whether or not the data was successfully added to the map.
	 */
	bool UpdateSubscribedInteractionMap(const rti1516_2025::InteractionClassHandle& InteractionHandle, const FString& InteractionClassName);

	/** Keyed off object class handles and points to their associated Unreal Engine actor. */
	TMap<rti1516_2025::ObjectClassHandle, TSoftClassPtr<AActor>> SubscribedObjectHandleClassMap;
	/** Keyed off object class handles and points to their attribute handles. */
	TMap<rti1516_2025::ObjectClassHandle, FAttributeHandleInfo> SubscribedObjectAttributeMap;
	/** Keyed off object class handles and points to their UHLAObjectData class representation. */
	TMap<rti1516_2025::ObjectClassHandle, TSubclassOf<UHLAObjectData>> ObjectHandleUClassMap;
	/** Keyed off object instance handles and points to their associated UHLAObjectData class. */
	TMap<rti1516_2025::ObjectInstanceHandle, TObjectPtr<UHLAObjectData>> ObjectInstanceClassDataMap;

	/** Keyed off of interaction class handles. Points to a struct that contains a map that contains parameter data keyed off of parameter handles. */
	TMap<rti1516_2025::InteractionClassHandle, FParameterHandleInfo> SubscribedInteractionMap;
	/** Keyed off interaction class handles and points to their UHLAInteractionData class representation. */
	TMap<rti1516_2025::InteractionClassHandle, TSubclassOf<UHLAInteractionData>> InteractionHandleUClassMap;

	//A TSet that tracks the UHLAObjectData objects for garbage collection
	UPROPERTY()
	TSet<TObjectPtr<UHLAObjectData>> ObjectInstanceClassDataSet;

	UPROPERTY()
	TObjectPtr<UHLARTISubsystem> RtiSubsystem;
	HLAFomManager* FomManager;

	TSharedRef<FHLAGameThreadQueue> WorkQueue = MakeShared<FHLAGameThreadQueue>();

	bool FederateReady = false;

	FHLAInteractionDispatcher InteractionDispatcher;
};
