// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAFederateSubsystem.h"

//Project headers
#include "DistributedGameManager.h"
#include "DISRuntime.h"
#include "HLA/HLAFomManager.h"
#include "HLA/HLAInterface.h"
#include "HLA/HLAInteractionData.h"
#include "HLA/HLAObjectData.h"
#include "HLA/HLAReceiveComponent.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLATypeDecoder.h"
#include "HLA/HLAValue.h"

//Unreal Engine headers
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(LogFederateSubsystem);

using namespace rti1516_2025;

void UHLAFederateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FomManager = &FDISRuntimeModule::Get().GetFomManager();
}

void UHLAFederateSubsystem::Deinitialize()
{
	WorkQueue->Empty();

	Super::Deinitialize();
}

void UHLAFederateSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	RtiSubsystem = InWorld.GetGameInstance()->GetSubsystem<UHLARTISubsystem>();
	RtiSubsystem->NotifyFederateSubsystemReady(this);
	RtiSubsystem->OnFederationExecutionUpdated.AddDynamic(this, &UHLAFederateSubsystem::HandleFederationExecutionUpdated);

	if (RtiSubsystem->GetFederationJoined())
	{
		HandleFederationExecutionUpdated(true, FString());
	}
}

void UHLAFederateSubsystem::OnWorldEndPlay(UWorld& InWorld)
{
	Super::OnWorldEndPlay(InWorld);

	if (RtiSubsystem)
	{
		RtiSubsystem->OnFederationExecutionUpdated.RemoveDynamic(this, &UHLAFederateSubsystem::HandleFederationExecutionUpdated);
	}
}

void UHLAFederateSubsystem::Tick(float DeltaTime)
{
	WorkQueue->Drain(0.002);
}

void UHLAFederateSubsystem::RtiConnectionLost(FString ErrorMessage)
{
	UE_LOG(LogFederateSubsystem, Warning, TEXT("RTI connection has been lost due to: %s"), *ErrorMessage);
	RtiSubsystem->HandleRtiConnectionLostCallback();
}

void UHLAFederateSubsystem::FederateResigned(FString ResignationReason)
{
	UE_LOG(LogFederateSubsystem, Warning, TEXT("Federate has resigned due to: %s"), *ResignationReason);
	RtiSubsystem->HandleFederateResignedCallback();
}

void UHLAFederateSubsystem::HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed)
{
	if (InFederationExecution)
	{
		if (ObjectHandleUClassMap.IsEmpty())
		{
			for (const auto& Pair : UHLAObjectFactory::Get().GetClassRegistry())
			{
				ObjectClassHandle Handle = RtiSubsystem->GetObjectClassHandle(Pair.Key);
				if (Handle.isValid())
				{
					ObjectHandleUClassMap.Add(Handle, Pair.Value);
				}
			}
		}

		if (InteractionHandleUClassMap.IsEmpty())
		{
			for (const auto& Pair : UHLAInteractionFactory::Get().GetClassRegistry())
			{
				InteractionClassHandle Handle = RtiSubsystem->GetInteractionClassHandle(Pair.Key);
				if (Handle.isValid())
				{
					InteractionHandleUClassMap.Add(Handle, Pair.Value);
				}
			}
		}

		ADistributedGameManager* DistributedGameManager = ADistributedGameManager::GetDistributedGameManager(Cast<UObject>(GetWorld()));
		if (DistributedGameManager)
		{
			UHLASubscriptionMappings* hlaSubscriptions = DistributedGameManager->HLASubscriptionMappings;
			if (hlaSubscriptions)
			{
				if (SubscribedObjectHandleClassMap.IsEmpty())
				{
					for (const FHLAObjectSubscription& hlaObjectSubscription : hlaSubscriptions->HLAObjectSubscriptions)
					{
						AddAndSubscribeToObjectClass(hlaObjectSubscription);
					}
				}
				if (SubscribedInteractionHandleSet.IsEmpty())
				{
					for (const FHLAInteractionSubscription& hlaInteractionSubscription : hlaSubscriptions->HLAInteractionSubscriptions)
					{
						AddAndSubscribeToInteractionClass(hlaInteractionSubscription);
					}
				}
			}
			else
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("No HLA Object Handle Mapping has been set within the Distributed Game Manager actor!"));
			}
		}
		else
		{
			UE_LOG(LogFederateSubsystem, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
		}
	}
	else
	{
		SubscribedObjectHandleClassMap.Empty();
		SubscribedObjectAttributeHandleSetMap.Empty();
		SubscribedAttributeHandleMap.Empty();
		ObjectHandleUClassMap.Empty();

		SubscribedInteractionHandleSet.Empty();
		ParameterHandleMap.Empty();
		InteractionHandleUClassMap.Empty();
		//Clear the whole map. Send actors get readded when a federation execution is rejoined.
		ClearObjectClassDataMap();

		WorkQueue->Empty();
	}

	FederateReady = InFederationExecution;
	OnFederateReadyChanged.Broadcast(InFederationExecution);
}

void UHLAFederateSubsystem::ClearObjectClassDataMap()
{
	TArray<TObjectPtr<UHLAObjectData>> Instances = ObjectInstanceClassDataSet.Array();
	ObjectInstanceClassDataSet.Empty();
	ObjectInstanceClassDataMap.Empty();
	for (UHLAObjectData* Data : Instances)
	{
		if (Data)
		{
			Data->OnObjectRemoved.Broadcast();
		}
	}
}

void UHLAFederateSubsystem::AddAndSubscribeToObjectClass(FHLAObjectSubscription ObjectToSubscribeTo)
{
	if (!FomManager)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("FOM Manager was not properly initialized. Object handle actor mapping was not added."));
		return;
	}

	if (!ObjectToSubscribeTo.ObjectClass)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Object Class was not set on %s's subscription mapping. Object handle actor mapping was not added."), *ObjectToSubscribeTo.FriendlyName);
		return;
	}

	FString objectClassName = GetDefault<UHLAObjectData>(ObjectToSubscribeTo.ObjectClass)->FomClassName;

	ObjectClassHandle objectHandle = RtiSubsystem->GetObjectClassHandle(objectClassName);
	if (!objectHandle.isValid())
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Class Handle was not found. Actor mapping was not added."));
		return;
	}

	//Don't allow duplicates
	if (SubscribedObjectHandleClassMap.Contains(objectHandle))
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Object %s is already subscribed to. The duplicate subscription entry for %s in the HLA Subscription Mappings file was ignored."),
			*objectClassName, *ObjectToSubscribeTo.FriendlyName);
		return;
	}

	//Load object info from the registry
	if (FomManager->GetRegistry().Objects.Contains(*objectClassName))
	{
		//Notify user if Actor SoftClassPtr was left null. May be on purpose if data only is desired
		if (ObjectToSubscribeTo.HLAObject.IsNull())
		{
			UE_LOG(LogFederateSubsystem, Warning, TEXT("%s is subscribed without an Actor class, so discovered instances will be data-only and no Actor will spawn."), *objectClassName);
		}

		//Get all attribute handles that need subscribed to, keeping any pre-existing attributes
		AttributeHandleSet attributeHandlesSet = SubscribedObjectAttributeHandleSetMap.FindRef(objectHandle);
		for (const FString& attributeName : ObjectToSubscribeTo.AttributesToSubscribeTo)
		{
			AttributeHandle newAttributeHandle = RtiSubsystem->GetAttributeHandle(objectHandle, attributeName);
			if (!newAttributeHandle.isValid())
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to get a valid handle for attribute %s of object %s from the RTI. Attribute not subscribed to."), *attributeName, *objectClassName);
				continue;
			}

			attributeHandlesSet.insert(newAttributeHandle);

			//Look up attribute in registry and store in map for future decoding 
			if (const HLAObjectAttribute* attributeRegistryEntry = FomManager->GetRegistry().FindObjectAttribute(objectClassName, attributeName))
			{
				TPair<ObjectClassHandle, AttributeHandle> attributePair(objectHandle, newAttributeHandle);
				SubscribedAttributeHandleMap.Add(attributePair, *attributeRegistryEntry);
			}
			else
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find %s as an attribute of the object %s in the registry. Attribute not subscribed to."), *attributeName, *objectClassName);
			}
		}

		//Get all interaction handles for directed interactions that need subscribed to
		InteractionClassHandleSet interactionClasses;
		for (const auto& directedInteraction : ObjectToSubscribeTo.DirectedInteractionsToSubscribeTo)
		{
			if (directedInteraction)
			{
				FString interactionFomName = GetDefault<UHLAInteractionData>(directedInteraction)->FomClassName;
				InteractionClassHandle interactionHandle = RtiSubsystem->GetInteractionClassHandle(interactionFomName);
				if (!interactionHandle.isValid())
				{
					UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to get a valid handle for interaction %s. Directed interaction not subscribed to for object %s."), *interactionFomName, *objectClassName);
					continue;
				}

				interactionClasses.insert(interactionHandle);
			}
		}

		SubscribedObjectHandleClassMap.Add(objectHandle, ObjectToSubscribeTo.HLAObject);
		SubscribedObjectAttributeHandleSetMap.Add(objectHandle, attributeHandlesSet);

		//Subscribe to object attributes and directed interactions
		RtiSubsystem->SubscribeObjectClassAttributes(objectHandle, attributeHandlesSet);
		RtiSubsystem->SubscribeObjectClassDirectedInteractions(objectHandle, interactionClasses);
	}
	else
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find object %s in the registry. The object and its attributes were not subscribed to."), *objectClassName);
	}
}

void UHLAFederateSubsystem::AddAndSubscribeToInteractionClass(FHLAInteractionSubscription InteractionToSubscribeTo)
{
	if (!FomManager)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("FOM Manager was not properly initialized. Interaction parameter mappings were not added."));
		return;
	}

	if (!InteractionToSubscribeTo.InteractionClass)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Interaction Class was not set on %s's subscription mapping. Interaction parameter mappings were not added."), *InteractionToSubscribeTo.FriendlyName);
		return;
	}

	FString interactionClassName = GetDefault<UHLAInteractionData>(InteractionToSubscribeTo.InteractionClass)->FomClassName;

	InteractionClassHandle interactionHandle = RtiSubsystem->GetInteractionClassHandle(interactionClassName);
	if (!interactionHandle.isValid())
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction Handle was not found in RTI for interaction %s. Interaction parameter mappings were not added."), *interactionClassName);
		return;
	}

	if (SubscribedInteractionHandleSet.Contains(interactionHandle))
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Interaction %s is already subscribed to. The duplicate subscription entry for %s in the HLA Subscription Mappings file was ignored."),
			*interactionClassName, *InteractionToSubscribeTo.FriendlyName);
		return;
	}

	//Load interaction info from the registry
	if (FomManager->GetRegistry().Interactions.Contains(*interactionClassName))
	{
		for (const FString& parameterName : InteractionToSubscribeTo.ParametersToHandle)
		{
			ParameterHandle newParameterHandle = RtiSubsystem->GetParameterHandle(interactionHandle, parameterName);
			if (!newParameterHandle.isValid())
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find a valid handle for parameter %s of interaction %s in the RTI. Mapping not added."), *parameterName, *interactionClassName);
				continue;
			}

			//Look up interaction parameter in registry and store in map for future decoding 
			if (const HLAInteractionParameter* parameterRegistryEntry = FomManager->GetRegistry().FindInteractionParameter(interactionClassName, parameterName))
			{
				TPair<InteractionClassHandle, ParameterHandle> parameterPair(interactionHandle, newParameterHandle);
				ParameterHandleMap.Add(parameterPair, *parameterRegistryEntry);
			}
			else
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find %s as a parameter of the interaction %s in the registry. Mapping not added."), *parameterName, *interactionClassName);
			}
		}

		SubscribedInteractionHandleSet.Add(interactionHandle);

		//Subscribe to interaction class
		RtiSubsystem->SubscribeInteractionClass(interactionHandle);
	}
	else
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find interaction %s in the registry. The interaction was not subscribed to."), *interactionClassName);
	}
}

void UHLAFederateSubsystem::HandleAttributeUpdates(const ObjectInstanceHandle& ObjectToUpdate, const AttributeHandleValueMap& attributeValues)
{
	//If not in a Federation execution, don't emit old or erroneous data
	if (!RtiSubsystem->GetFederationJoined())
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Federate is not currently in a Federate Execution. Could not handle attribute updates."));
		return;
	}

	if (!FomManager)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("FOM Manager was not properly initialized. Could not handle attribute updates."));
		return;
	}

	UHLAObjectData* instance = ObjectInstanceClassDataMap.FindRef(ObjectToUpdate);
	if (!instance || !instance->HlaObjectClassHandle.IsValid() || instance->LocallyOwned)
	{
		return;
	}

	//Iterate over all attributes that need updated
	TArray<FHLAPropertyDataWithDataType> attributesToSet;
	for (const auto& pair : attributeValues)
	{
		const HLAObjectAttribute* attribute = SubscribedAttributeHandleMap.Find({ *instance->HlaObjectClassHandle, pair.first });
		if (!attribute)
		{
			continue;
		}

		//Decode and store in attribute array
		if (UHLAValue* decodedAttribute = HLATypeDecoder::FindAndDecodeDataType(FomManager->GetRegistry(), attribute->DataType, pair.second))
		{
			if (!instance->AttributeNameToHandleMap.Contains(attribute->Name))
			{
				instance->AttributeNameToHandleMap.Add(attribute->Name, pair.first);
			}

			if (!instance->AttributeNameToDataMap.Contains(attribute->Name))
			{
				instance->AttributeNameToDataMap.Add(attribute->Name, *attribute);
			}

			attributesToSet.Add(FHLAPropertyDataWithDataType(attribute->Name, attribute->DataType, decodedAttribute));
		}
	}

	//Notify the UHLAObjectData instance to update its attributes
	instance->PostDecode(attributesToSet);
}

void UHLAFederateSubsystem::ProvideAttributeValueUpdate(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{
	//If not in a Federation execution, don't emit old or erroneous data
	if (!RtiSubsystem->GetFederationJoined())
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Federate is not currently in a Federate Execution. Could not provide attribute value updates."));
		return;
	}

	if (const auto* associatedDataClass = ObjectInstanceClassDataMap.Find(ObjectInstance); associatedDataClass && *associatedDataClass)
	{
		(*associatedDataClass)->ProvideAttributeValueUpdates(Attributes);
	}
}

void UHLAFederateSubsystem::HandleNewHLAEntity(const ObjectInstanceHandle& NewObjectInstance, const ObjectClassHandle& ObjectClass, FString ObjectInstanceName)
{
	//If not in a Federation execution, don't emit old or erroneous data
	if (!RtiSubsystem->GetFederationJoined())
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Federate is not currently in a Federate Execution. Could not spawn an HLA entity."));
		return;
	}

	RtiSubsystem->AddToAllObjectInstanceMaps(NewObjectInstance, ObjectClass, ObjectInstanceName);

	UHLAObjectData* instance = nullptr;
	if (const auto* classData = ObjectHandleUClassMap.Find(ObjectClass); classData && *classData)
	{
		instance = CreateObjectClassData(*classData, NewObjectInstance, ObjectClass, ObjectInstanceName);
		SpawnNewHLAObject(instance);
	}
	else
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Failed to find a valid UClass for the given Object Class Handle for %s."), *ObjectInstanceName);
	}

	//Request all attributes after spawning that are subscribed to for the object class
	//TODO: Investigate only requesting if no update has occurred after a period of time. Always requesting can cause duplicate attribute handling calls if the object also initialize values on spawn. 
	//(i.e. Both ProvideAttributeValueUpdates and UpdateAttributeValues occur back to back in HLAObjectData.)
	if (const auto* objectAttributes = SubscribedObjectAttributeHandleSetMap.Find(ObjectClass))
	{
		VariableLengthData userTag;
		RtiSubsystem->RequestAttributeValueUpdate(NewObjectInstance, *objectAttributes, userTag);
	}

	if (instance)
	{
		OnObjectDiscovered.Broadcast(instance);
	}
}

UHLAObjectData* UHLAFederateSubsystem::CreateObjectClassData(TSubclassOf<UHLAObjectData> ObjectClass, const ObjectInstanceHandle& NewObjectInstance, const ObjectClassHandle& ClassHandle, const FString& InstanceName)
{
	UHLAObjectData* objectClassData = NewObject<UHLAObjectData>(this, ObjectClass);
	objectClassData->ObjectInstanceName = InstanceName;
	objectClassData->HlaObjectClassHandle = MakeUnique<ObjectClassHandle>(ClassHandle);
	objectClassData->HlaObjectInstanceHandle = MakeUnique<ObjectInstanceHandle>(NewObjectInstance);
	ObjectInstanceClassDataMap.Add(NewObjectInstance, objectClassData);
	ObjectInstanceClassDataSet.Add(objectClassData);
	return objectClassData;
}

void UHLAFederateSubsystem::SpawnNewHLAObject(UHLAObjectData* ObjectClassData)
{
	if (!ObjectClassData || !ObjectClassData->HlaObjectClassHandle.IsValid())
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Failed to spawn new HLA object as an invalid HLA Object Class Data object was passed."));
		return;
	}

	UClass* associatedClass = nullptr;
	if (const auto* associatedSoftClassReference = SubscribedObjectHandleClassMap.Find(*ObjectClassData->HlaObjectClassHandle); associatedSoftClassReference && !associatedSoftClassReference->IsNull())
	{
		associatedClass = associatedSoftClassReference->LoadSynchronous();
		if (!associatedClass)
		{
			UE_LOG(LogFederateSubsystem, Warning, TEXT("Failed to load the mapped Actor class %s for object %s."), *associatedSoftClassReference->ToString(), *ObjectClassData->ObjectInstanceName);
		}
	}

	//If an actor has been found, spawn one and relay information to the associated component
	if (associatedClass)
	{
		FTransform spawnTransform = FTransform(FRotator(), FVector());

		//Defer spawning of the actor. Allows an uncompleted actor reference to be used to add a tag to prior to finishing spawning of the actor.
		AActor* spawnedActor = GetWorld()->SpawnActorDeferred<AActor>(associatedClass, spawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		if (spawnedActor)
		{
			//Store the ObjectInstanceHandle and that this object was spawned from the network -- This gets used later by the HLAReceiveComponent
			FInitialHLAConditions initialHLAConditions = FInitialHLAConditions(ObjectClassData);
			InitialEntityConditions.Add(spawnedActor, initialHLAConditions);

			UGameplayStatics::FinishSpawningActor(spawnedActor, spawnTransform);

			//Verify new actor has an HLA Receive component
			UHLAReceiveComponent* hlaReceiveComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(spawnedActor);
			if (hlaReceiveComponent == nullptr)
			{
				UE_LOG(LogFederateSubsystem, Warning, TEXT("%s has no HLA Receive Component, so it won't receive updates for %s."),
					*spawnedActor->GetName(), *ObjectClassData->ObjectInstanceName);
			}
		}
	}
}

UHLAObjectData* UHLAFederateSubsystem::RegisterOwnedObject(TSubclassOf<UHLAObjectData> ObjectClass, const TArray<FString>& AttributesToPublish,
	const TArray<TSubclassOf<UHLAInteractionData>> DirectedInteractionsToSubscribeTo)
{
	if (!FomManager)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("FOM Manager was not properly initialized. Could not register an owned HLA Object Class Data."));
		return nullptr;
	}

	if (!ObjectClass)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Object Class was not set. Could not register an owned HLA Object Class Data."));
		return nullptr;
	}

	FString objectClassName = GetDefault<UHLAObjectData>(ObjectClass)->FomClassName;

	ObjectClassHandle objectHandle = RtiSubsystem->GetObjectClassHandle(objectClassName);
	if (!objectHandle.isValid())
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Class Handle was not found."));
		return nullptr;
	}

	if (!ObjectHandleUClassMap.Contains(objectHandle))
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("No generated data class exists for %s, so it cannot be registered as an owned object."), *objectClassName);
		return nullptr;
	}

	TMap<FString, AttributeHandle> attributeNameToHandleMapLocal;
	TMap<FString, HLAObjectAttribute> attributeNameToDataMapLocal;
	AttributeHandleSet attributeHandlesSet = AttributeHandleSet();
	//Get the registry data and attribute handles for each attribute to be published by this object
	for (const FString& attributeName : AttributesToPublish)
	{
		AttributeHandle newAttributeHandle = RtiSubsystem->GetAttributeHandle(objectHandle, attributeName);
		if (!newAttributeHandle.isValid())
		{
			UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Attribute Handle was not found for %s. Skipping..."), *attributeName);
			continue;
		}

		if (const auto* attributeData = FomManager->GetRegistry().FindObjectAttribute(objectClassName, attributeName))
		{
			attributeNameToDataMapLocal.Add(attributeName, *attributeData);
		}
		else
		{
			UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find data in the registry pertaining to attribute %s. Skipping..."), *attributeName);
			continue;
		}

		attributeNameToHandleMapLocal.Add(attributeName, newAttributeHandle);
		attributeHandlesSet.insert(newAttributeHandle);
	}

	RtiSubsystem->PublishObjectClassAttributes(objectHandle, attributeHandlesSet);

	InteractionClassHandleSet interactionClasses;
	for (const auto& directedInteraction : DirectedInteractionsToSubscribeTo)
	{
		if (directedInteraction)
		{
			FString interactionFomName = GetDefault<UHLAInteractionData>(directedInteraction)->FomClassName;
			InteractionClassHandle interactionHandle = RtiSubsystem->GetInteractionClassHandle(interactionFomName);
			if (!interactionHandle.isValid())
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to get a valid handle for interaction %s. Directed interaction not subscribed to for object %s."), *interactionFomName, *objectClassName);
				continue;
			}

			interactionClasses.insert(interactionHandle);
		}
	}

	if (interactionClasses.size() > 0)
	{
		RtiSubsystem->SubscribeObjectClassDirectedInteractions(objectHandle, interactionClasses);
	}

	ObjectInstanceHandle hlaObjectInstanceHandle = RtiSubsystem->RegisterObjectInstance(objectHandle);
	if (hlaObjectInstanceHandle.isValid())
	{
		//Create a data class for the new object
		UHLAObjectData* hlaObjectData = CreateObjectClassData(ObjectClass, hlaObjectInstanceHandle, objectHandle, RtiSubsystem->GetObjectInstanceName(hlaObjectInstanceHandle));
		if (hlaObjectData)
		{
			//Set its variables with those built locally
			hlaObjectData->AttributeNameToHandleMap = attributeNameToHandleMapLocal;
			hlaObjectData->AttributeNameToDataMap = attributeNameToDataMapLocal;
			hlaObjectData->LocallyOwned = true;
		}
		return hlaObjectData;
	}
	else
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to register an object instance for %s."), *objectClassName);
		return nullptr;
	}
}

void UHLAFederateSubsystem::ReleaseOwnedObject(UHLAObjectData* ObjectToRelease)
{
	if (ObjectToRelease && ObjectToRelease->HlaObjectInstanceHandle.IsValid() && ObjectToRelease->LocallyOwned)
	{
		if (RtiSubsystem->GetFederationJoined())
		{
			VariableLengthData tag;
			RtiSubsystem->DeleteObjectInstance(*ObjectToRelease->HlaObjectInstanceHandle, tag);
		}
		RemoveObjectInstance(*ObjectToRelease->HlaObjectInstanceHandle);
	}
}

void UHLAFederateSubsystem::RemoveObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstanceToRemove)
{
	RtiSubsystem->RemoveFromAllObjectInstanceMaps(ObjectInstanceToRemove);

	TObjectPtr<UHLAObjectData> objectInstance = nullptr;
	if (ObjectInstanceClassDataMap.RemoveAndCopyValue(ObjectInstanceToRemove, objectInstance) && objectInstance)
	{
		ObjectInstanceClassDataSet.Remove(objectInstance);
		objectInstance->OnObjectRemoved.Broadcast();
	}
}

void UHLAFederateSubsystem::ReceiveInteraction(const InteractionClassHandle& ClassHandle, const ParameterHandleValueMap& ParameterValues)
{
	//If not in a Federation execution, don't emit old or erroneous data
	if (!RtiSubsystem->GetFederationJoined())
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Federate is not currently in a Federate Execution. Skipping a received interaction."));
		return;
	}

	if (const auto* classData = InteractionHandleUClassMap.Find(ClassHandle); classData && *classData)
	{
		if (UHLAInteractionData* interactionData = CreateInteractionClassData(*classData, ClassHandle, ParameterValues))
		{
			OnReceivedInteraction.Broadcast(interactionData);
		}
	}
	else
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Failed to find a valid UClass for the received interaction's Class Handle."));
	}
}

void UHLAFederateSubsystem::ReceiveDirectedInteraction(const InteractionClassHandle& ClassHandle, const ObjectInstanceHandle& ObjectInstance, const ParameterHandleValueMap& ParameterValues)
{
	//If not in a Federation execution, don't emit old or erroneous data
	if (!RtiSubsystem->GetFederationJoined())
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Federate is not currently in a Federate Execution. Skipping a received directed interaction."));
		return;
	}

	if (const auto* associatedDataClass = ObjectInstanceClassDataMap.Find(ObjectInstance); associatedDataClass && *associatedDataClass)
	{
		if (const auto* classData = InteractionHandleUClassMap.Find(ClassHandle); classData && *classData)
		{
			if (UHLAInteractionData* interactionData = CreateInteractionClassData(*classData, ClassHandle, ParameterValues))
			{
				(*associatedDataClass)->OnReceivedDirectedInteraction.Broadcast(interactionData);
			}
		}
		else
		{
			UE_LOG(LogFederateSubsystem, Warning, TEXT("Failed to find a valid UClass for the received directed interaction's Class Handle."));
		}
	}
	else
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find HLA object instance to forward directed interaction to. Decode failed..."));
	}
}

UHLAInteractionData* UHLAFederateSubsystem::CreateInteractionClassData(TSubclassOf<UHLAInteractionData> InteractionClass, const InteractionClassHandle& ClassHandle, const ParameterHandleValueMap& ParameterValues)
{
	if (!FomManager)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("FOM Manager was not properly initialized. Could not create interaction data."));
		return nullptr;
	}

	UHLAInteractionData* interactionData = NewObject<UHLAInteractionData>(this, *InteractionClass);
	interactionData->HlaInteractionClassHandle = MakeUnique<InteractionClassHandle>(ClassHandle);

	//Iterate over all parameters
	TArray<FHLAPropertyDataWithDataType> parametersToSet;
	for (const auto& parameter : ParameterValues)
	{
		ParameterHandle pHandle = parameter.first;
		const VariableLengthData& pData = parameter.second;

		TPair<InteractionClassHandle, ParameterHandle> parameterPair(ClassHandle, pHandle);

		if (const HLAInteractionParameter* parameterRegistryEntry = ParameterHandleMap.Find(parameterPair))
		{
			//Decode and add to parameter array
			if (UHLAValue* decodedInteraction = HLATypeDecoder::FindAndDecodeDataType(FomManager->GetRegistry(), parameterRegistryEntry->DataType, pData))
			{
				parametersToSet.Add(FHLAPropertyDataWithDataType(parameterRegistryEntry->Name, parameterRegistryEntry->DataType, decodedInteraction));
			}
			else
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Decode of interaction parameter for interaction %s failed. Skipping..."), *interactionData->FomClassName);
			}
		}
	}

	if (!parametersToSet.IsEmpty())
	{
		//Notify UHLAInteractionData instance to update its parameters
		interactionData->PostDecode(parametersToSet);
	}
	return interactionData;
}

UHLAInteractionData* UHLAFederateSubsystem::CreateInteraction(TSubclassOf<UHLAInteractionData> InteractionClass)
{
	//If not in a Federation execution, don't emit old or erroneous data
	if (!RtiSubsystem->GetFederationJoined())
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Federate is not currently in a Federate Execution. Could not create an interaction."));
		return nullptr;
	}

	if (!InteractionClass)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Interaction Class was not set. Could not create an interaction."));
		return nullptr;
	}

	FString InteractionClassName = GetDefault<UHLAInteractionData>(InteractionClass)->FomClassName;

	InteractionClassHandle interactionHandle = RtiSubsystem->GetInteractionClassHandle(InteractionClassName);
	if (!interactionHandle.isValid())
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction Class Handle was not found."));
		return nullptr;
	}

	UHLAInteractionData* interactionData = CreateInteractionClassData(InteractionClass, interactionHandle, ParameterHandleValueMap());

	return interactionData;
}
