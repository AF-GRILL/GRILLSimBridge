// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAReceiveComponent.h"
#include "HLA/HLASendComponent.h"
#include "HLA/HLAInterface.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFomManager.h"
#include "HLA/HLATypeDecoder.h"
#include "HLA/HLASubscriptionMappings.h"
#include "HLA/HLAValue.h"
#include "DistributedGameManager.h"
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

	WorldRef = &InWorld;

	RtiSubsystem = WorldRef->GetGameInstance()->GetSubsystem<UHLARTISubsystem>();
	RtiSubsystem->NotifyFederateSubsystemReady(this);
	RtiSubsystem->OnFederationExecutionUpdated.AddDynamic(this, &UHLAFederateSubsystem::HandleFederationExecutionUpdated);

	if (RtiSubsystem->JoinedExecution)
	{
		HandleFederationExecutionUpdated(true, FString());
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
		if (ObjectHandleClassMap.IsEmpty())
		{
			ADistributedGameManager* DistributedGameManager = ADistributedGameManager::GetDistributedGameManager(Cast<UObject>(WorldRef));
			if (DistributedGameManager)
			{
				UHLASubscriptionMappings* hlaSubscriptions = DistributedGameManager->HLASubscriptionMappings;
				if (hlaSubscriptions)
				{
					for (const FHLAObjectSubscription& hlaObjectSubscription : hlaSubscriptions->HLAObjectSubscriptions)
					{
						AddObjectHandleActorMapping(hlaObjectSubscription.ObjectClassName, hlaObjectSubscription.HLAObject, hlaObjectSubscription.AttributesToSubscribeTo);
					}
					for (const FHLAInteractionSubscription& hlaInteractionSubscription : hlaSubscriptions->HLAInteractionSubscriptions)
					{
						AddInteractionParameterMapping(hlaInteractionSubscription.InteractionClassName, hlaInteractionSubscription.ParametersToHandle);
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
	}
	else
	{
		ObjectHandleClassMap.Empty();
		ObjectAttributeHandleSetMap.Empty();
		AttributeHandleMap.Empty();
		InteractionHandleMap.Empty();
		ParameterHandleMap.Empty();
		ClearObjectInstanceActors();
	}
}

void UHLAFederateSubsystem::ClearObjectInstanceActors()
{
	for (auto pair : ObjectInstanceActorMap)
	{
		//Only destroy HLA entities that were received
		if (pair.Value && IHLAInterface::Execute_GetActorHLAReceiveComponent(pair.Value))
		{
			pair.Value->OnDestroyed.RemoveDynamic(this, &UHLAFederateSubsystem::HandleOnHLAEntityDestroyed);

			pair.Value->Destroy();
		}
	}

	//Clear the whole map. Send actors get readded when a federation execution is rejoined.
	ObjectInstanceActorMap.Empty();
}

void UHLAFederateSubsystem::AddObjectHandleActorMapping(FString RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor, TArray<FString> AttributesToSubscribeTo)
{
	if (!FomManager)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("FOM Manager was not properly initialized. Object handle actor mapping was not added."));
		return;
	}

	ObjectClassHandle objectHandle = RtiSubsystem->GetObjectClassHandle(RtiObjectClassName);
	if (!objectHandle.isValid())
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Class Handle was not found. Actor mapping was not added."));
		return;
	}

	//Try to find the existing actor, and overwrite if necessary
	TSoftClassPtr<AActor>* existingSoftClassReference = ObjectHandleClassMap.Find(objectHandle);

	if (existingSoftClassReference != nullptr && *existingSoftClassReference != nullptr)
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("An object handle mapping already exists for %s and is currently linked to %s. This object handle will now point to: %s"),
			*RtiObjectClassName, *existingSoftClassReference->GetAssetName(), *AssociatedActor.GetAssetName());
	}

	ObjectHandleClassMap.Add(objectHandle, AssociatedActor);

	//Load object info from the registry
	auto objectRegistryEntry = FomManager->GetRegistry().Objects.Find(*RtiObjectClassName);

	//Get all attribute handles that need subscribed to
	AttributeHandleSet attributeHandlesSet = AttributeHandleSet();
	for (const FString& attributeName : AttributesToSubscribeTo)
	{
		AttributeHandle newAttributeHandle = RtiSubsystem->GetAttributeHandle(objectHandle, attributeName);
		if (!newAttributeHandle.isValid())
		{
			UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Attribute %s for object %s was not subscribed to! Skipping..."), *attributeName, *RtiObjectClassName);
			continue;
		}

		attributeHandlesSet.insert(newAttributeHandle);

		//Look up attribute in registry and store in map for future decoding 
		if (objectRegistryEntry)
		{
			if (const auto& attributeRegistryEntry = objectRegistryEntry->Get()->Attributes.Find(*attributeName); attributeRegistryEntry)
			{
				TPair<ObjectClassHandle, AttributeHandle> attributePair(objectHandle, newAttributeHandle);
				AttributeHandleMap.Add(attributePair, *attributeRegistryEntry);
			}
		}
	}

	ObjectAttributeHandleSetMap.Add(objectHandle, attributeHandlesSet);

	//Subscribe to object attributes
	RtiSubsystem->SubscribeObjectClassAttributes(objectHandle, attributeHandlesSet);
}

void UHLAFederateSubsystem::AddInteractionParameterMapping(FString InteractionClassName, TArray<FString> ParametersToSubscribeTo)
{
	if (!FomManager)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("FOM Manager was not properly initialized. Interaction mapping was not added."));
		return;
	}

	InteractionClassHandle interactionHandle = RtiSubsystem->GetInteractionClassHandle(InteractionClassName);
	if (!interactionHandle.isValid())
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction Handle was not found. Parameter mappings were not added."));
		return;
	}

	//Load interaction info from the registry
	auto interactionRegistryEntry = FomManager->GetRegistry().Interactions.Find(*InteractionClassName);

	if (interactionRegistryEntry)
	{
		InteractionHandleMap.Add(interactionHandle, *interactionRegistryEntry->Get());
	}

	for (const FString& parameterName : ParametersToSubscribeTo)
	{
		ParameterHandle newParameterHandle = RtiSubsystem->GetParameterHandle(interactionHandle, parameterName);
		if (!newParameterHandle.isValid())
		{
			UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction parameter %s for interaction %s was not found! Skipping..."), *parameterName, *InteractionClassName);
			continue;
		}

		//Look up interaction parameter in registry and store in map for future decoding 
		if (interactionRegistryEntry)
		{
			if (const auto& parameterRegistryEntry = interactionRegistryEntry->Get()->Parameters.Find(*parameterName); parameterRegistryEntry)
			{
				TPair<InteractionClassHandle, ParameterHandle> parameterPair(interactionHandle, newParameterHandle);
				ParameterHandleMap.Add(parameterPair, *parameterRegistryEntry);
			}
		}
	}

	//Subscribe to interaction class
	RtiSubsystem->SubscribeInteractionClass(interactionHandle);
}

void UHLAFederateSubsystem::HandleOnHLAEntityDestroyed(AActor* DestroyedActor)
{
	bool anyRemoved = false;

	//Remove the actor from the dis entity mapping
	UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(DestroyedActor);

	if (HLAComponent != nullptr && HLAComponent->HlaObjectInstanceHandle.IsValid())
	{
		anyRemoved = RemoveHLAEntityFromMap(*HLAComponent->HlaObjectInstanceHandle.Get());
	}

	if (!anyRemoved)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to remove %s from the Entity Map!"), *DestroyedActor->GetName());
	}
}

void UHLAFederateSubsystem::HandleAttributeUpdate(const ObjectInstanceHandle& ObjectToUpdate, const AttributeHandle& AttributeToUpdate, const VariableLengthData& UpdatedValue)
{
	if (const auto& associatedActor = ObjectInstanceActorMap.Find(ObjectToUpdate); associatedActor != nullptr && *associatedActor != nullptr)
	{
		//If an actor was found, relay information to the associated component
		UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(*associatedActor);

		if (HLAComponent != nullptr)
		{
			ObjectClassHandle knownObjectHandle = RtiSubsystem->GetKnownObjectClassHandle(ObjectToUpdate);

			if (!knownObjectHandle.isValid())
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find known object handle for given object instance handle. Skipping attribute update..."))
					return;
			}

			TPair<ObjectClassHandle, AttributeHandle> attributePair(knownObjectHandle, AttributeToUpdate);
			const HLAObjectAttribute& attributeRegistryEntry = AttributeHandleMap.FindRef(attributePair);

			UHLAValue* decodedAttribute = HLATypeDecoder::FindAndDecodeDataType(FomManager->GetRegistry(), attributeRegistryEntry.DataType, UpdatedValue);
			if (decodedAttribute)
			{
				HLAComponent->HandleAttributeUpdate(AttributeToUpdate, attributeRegistryEntry.Name, attributeRegistryEntry.DataType, decodedAttribute);
			}
			else
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Decode of attribute %s failed. Skipping..."), *attributeRegistryEntry.Name);
			}
		}
	}
}

void UHLAFederateSubsystem::HandleAttributeUpdates(const ObjectInstanceHandle& ObjectToUpdate, const AttributeHandleValueMap& attributeValues)
{
	for (const auto& pair : attributeValues)
	{
		HandleAttributeUpdate(ObjectToUpdate, pair.first, pair.second);
	}
}

void UHLAFederateSubsystem::ProvideAttributeValueUpdate(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{
	if (const auto& associatedActor = ObjectInstanceActorMap.Find(ObjectInstance); associatedActor != nullptr && *associatedActor != nullptr)
	{
		//If an actor was found, relay information to the associated component
		UHLASendComponent* HLAComponent = IHLAInterface::Execute_GetActorHLASendComponent(*associatedActor);

		if (HLAComponent != nullptr)
		{
			HLAComponent->ProvideAttributeValueUpdates(Attributes);
		}
	}
}

TMap<FString, UHLAValue*> UHLAFederateSubsystem::DecodeInteractionParameters(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues)
{
	TMap<FString, UHLAValue*> interactionParameterValues;
	for (const auto& parameter : ParameterValues)
	{
		ParameterHandle pHandle = parameter.first;
		const VariableLengthData& pData = parameter.second;

		TPair<InteractionClassHandle, ParameterHandle> parameterPair(InteractionClass, pHandle);
		const HLAInteractionParameter& parameterRegistryEntry = ParameterHandleMap.FindRef(parameterPair);

		UHLAValue* decodedInteraction = HLATypeDecoder::FindAndDecodeDataType(FomManager->GetRegistry(), parameterRegistryEntry.DataType, pData);
		if (decodedInteraction)
		{
			interactionParameterValues.Add(parameterRegistryEntry.Name, decodedInteraction);
		}
		else
		{
			UE_LOG(LogFederateSubsystem, Error, TEXT("Decode of interaction %s failed. Skipping..."), *parameterRegistryEntry.Name);
		}
	}

	return interactionParameterValues;
}

void UHLAFederateSubsystem::ReceiveInteraction(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues)
{
	if (HLAInteraction* interactionRegistryEntry = InteractionHandleMap.Find(InteractionClass))
	{
		TMap<FString, UHLAValue*> interactionParameterValues = DecodeInteractionParameters(InteractionClass, ParameterValues);
		FInteractionData interactionToBroadcast = FInteractionData(interactionRegistryEntry->FullName, interactionParameterValues);
		OnReceivedInteraction.Broadcast(interactionToBroadcast);
	}
	else
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to find received interaction in handle map. Decode failed..."));
	}
}

void UHLAFederateSubsystem::ReceiveDirectedInteraction(const InteractionClassHandle& InteractionClass, const ObjectInstanceHandle& ObjectInstance, const ParameterHandleValueMap& ParameterValues)
{
	if (const auto& associatedActor = ObjectInstanceActorMap.Find(ObjectInstance); associatedActor != nullptr && *associatedActor != nullptr)
	{
		TMap<FString, UHLAValue*> interactionParameterValues = DecodeInteractionParameters(InteractionClass, ParameterValues);

		//If an actor was found, relay information to the associated component
		UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(*associatedActor);

		if (HLAComponent != nullptr)
		{
			const HLAInteraction& interactionRegistryEntry = InteractionHandleMap.FindRef(InteractionClass);

			HLAComponent->HandleDirectedInteraction(InteractionClass, interactionRegistryEntry.FullName, interactionParameterValues);
		}
	}
}

void UHLAFederateSubsystem::SpawnNewHLAEntity(const ObjectInstanceHandle& NewObjectInstance, const ObjectClassHandle& ObjectClass, FString ObjectInstanceName)
{
	if (!RtiSubsystem->JoinedExecution)
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Federate is not currently in a Federate Execution. Please join one before trying to spawn an entity."));
		return;
	}

	UClass* associatedClass = nullptr;

	if (const auto& associatedSoftClassReference = ObjectHandleClassMap.Find(ObjectClass); associatedSoftClassReference != nullptr)
	{
		RtiSubsystem->AddToAllObjectInstanceMaps(NewObjectInstance, ObjectClass, ObjectInstanceName);

		associatedClass = associatedSoftClassReference->LoadSynchronous();

		if (associatedClass == nullptr)
		{
			UE_LOG(LogFederateSubsystem, Warning, TEXT("Mapping points to a null class for the object instance handle of %s"), *ObjectInstanceName);
			return;
		}
	}

	//If an actor has been found, spawn one and relay information to the associated component
	if (associatedClass != nullptr)
	{
		FTransform spawnTransform = FTransform(FRotator(), FVector());

		//Defer spawning of the actor. Allows an uncompleted actor reference to be used to add a tag to prior to finishing spawning of the actor.
		AActor* spawnedActor = WorldRef->SpawnActorDeferred<AActor>(associatedClass, spawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		if (spawnedActor != nullptr)
		{
			//Store the ObjectInstanceHandle and that this object was spawned from the network -- This gets used later by the HLAReceiveComponent
			TSharedPtr<ObjectInstanceHandle> handlePtr = MakeShared<ObjectInstanceHandle>(NewObjectInstance);
			FInitialHLAConditions initialHLAConditions = FInitialHLAConditions(handlePtr, true);
			InitialEntityConditions.Add(spawnedActor, initialHLAConditions);

			UGameplayStatics::FinishSpawningActor(spawnedActor, spawnTransform);
			//Add actor to the map
			AddHLAEntityToMap(NewObjectInstance, spawnedActor, ObjectInstanceName);
			spawnedActor->OnDestroyed.AddDynamic(this, &UHLAFederateSubsystem::HandleOnHLAEntityDestroyed);

			//After spawning, request all attributes that are subscribed to for the object class
			if (const auto& objectAttributes = ObjectAttributeHandleSetMap.Find(ObjectClass); objectAttributes != nullptr)
			{
				VariableLengthData userTag;
				RtiSubsystem->RequestAttributeValueUpdate(NewObjectInstance, *objectAttributes, userTag);
			}
		}
	}
	else
	{
		//Otherwise notify the user that no such mapping exists
		UE_LOG(LogFederateSubsystem, Warning, TEXT("No mapping exists between an actor and the HLA object instance handle of: %s."), *ObjectInstanceName);
	}
}

bool UHLAFederateSubsystem::AddHLAEntityToMap(const ObjectInstanceHandle& NewObjectInstanceHandle, AActor* NewActor, FString NewObjectInstanceName)
{
	bool successful = false;

	if (!NewActor)
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("Given Game Object to add to HLA object instance handle map was null. Skipping adding it..."));
		return successful;
	}

	//Check to see if there is an associated actor for the entity ID already
	auto associatedActor = ObjectInstanceActorMap.Find(NewObjectInstanceHandle);
	if (associatedActor != nullptr && *associatedActor != nullptr)
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("An HLA object instance handle mapping already exists for %s and is linked to %s. This entity ID will now point to: %s"),
			*NewObjectInstanceName, *(*associatedActor)->GetFName().ToString(), *NewActor->GetFName().ToString());
	}

	ObjectInstanceActorMap.Add(NewObjectInstanceHandle, NewActor);

	successful = true;
	return successful;
}

void UHLAFederateSubsystem::RemoveObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstanceToRemove)
{
	RtiSubsystem->RemoveFromAllObjectInstanceMaps(ObjectInstanceToRemove);

	if (const auto& associatedActor = ObjectInstanceActorMap.Find(ObjectInstanceToRemove); associatedActor != nullptr && *associatedActor != nullptr)
	{
		//Calls HandleOnHLAEntityDestroyed to remove from the map. This event is bound within SpawnNewHLAEntity
		(*associatedActor)->Destroy();
	}
}

bool UHLAFederateSubsystem::RemoveHLAEntityFromMap(const ObjectInstanceHandle& ObjectInstanceToRemove)
{
	if (ObjectInstanceToRemove.isValid())
	{
		const int AmountRemoved = ObjectInstanceActorMap.Remove(ObjectInstanceToRemove);
		return (AmountRemoved > 0);
	}

	return false;
}
