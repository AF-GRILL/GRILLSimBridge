// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "DIS/DISEntityManager.h"
#include "DIS/DIS_BPFL.h"
#include "DIS/PDUProcessor.h"
#include "DIS/DISReceiveComponent.h"
#include "DIS/DISClassEnumMappings.h"
#include "DIS/DISInterface.h"
#include "Kismet/GameplayStatics.h"
#include "DistributedGameManager.h"
#include "GeoReferencingSystem.h"

DEFINE_LOG_CATEGORY(LogDISEntityManager);

void UDISEntityManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UDISEntityManager::Deinitialize()
{
	Super::Deinitialize();
}

void UDISEntityManager::Setup(TWeakObjectPtr<ADistributedGameManager> DistributedManager)
{
	WorldRef = GetWorld();
	DistributedGameManager = DistributedManager;

	UPDUProcessor* pduProcessor = WorldRef->GetGameInstance()->GetSubsystem<UPDUProcessor>();

	pduProcessor->OnEntityStatePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleEntityStatePDU);
	pduProcessor->OnEntityStateUpdatePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleEntityStateUpdatePDU);
	pduProcessor->OnFirePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleFirePDU);
	pduProcessor->OnDetonationPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleDetonationPDU);
	pduProcessor->OnRemoveEntityPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleRemoveEntityPDU);
	pduProcessor->OnStopFreezePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleStopFreezePDU);
	pduProcessor->OnStartResumePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleStartResumePDU);
	pduProcessor->OnElectromagneticEmissionsPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleElectromagneticEmissionsPDU);
	pduProcessor->OnDesignatorPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleDesignatorPDU);
	pduProcessor->OnSignalPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleSignalPDU);

	GeoReferencingSystem = AGeoReferencingSystem::GetGeoReferencingSystem(Cast<UObject>(WorldRef));

	bool validGameManager = DistributedGameManager.IsValid();
	if (validGameManager && DistributedGameManager->DISClassEnum)
	{
		//Initialize DISClassMappings from the loaded settings
		for (const FDISClassEnumStruct& DISMapping : DistributedGameManager->DISClassEnum->DISClassEnumArray)
		{
			for (const FEntityType& EntityType : DISMapping.AssociatedDISEnumerations)
			{
				//Store wildcards and non-wildcards separately				
				if (EntityType.HasWildcards())
				{
					//Check to see if there is an associated actor for the wildcard already
					TSoftClassPtr<AActor>* existingWildcardReference = WildcardMappings.Find(EntityType);

					if (existingWildcardReference != nullptr && *existingWildcardReference != nullptr)
					{
						UE_LOG(LogDISEntityManager, Warning, TEXT("A wildcard mapping already exists for %s and is currently linked to %s. This wildcard will now point to: %s"), *EntityType.ToString(), *existingWildcardReference->GetAssetName(), *DISMapping.DISEntity.GetAssetName());
					}

					WildcardMappings.Add(EntityType, DISMapping.DISEntity);
				}
				else
				{
					//Check to see if there is an associated actor for the entity type already
					TSoftClassPtr<AActor>* associatedSoftClassReference = DISClassMappings.Find(EntityType);

					if (associatedSoftClassReference != nullptr && *associatedSoftClassReference != nullptr)
					{
						UE_LOG(LogDISEntityManager, Warning, TEXT("A DIS Enumeration mapping already exists for %s and is linked to %s. This enumeration will now point to: %s"), *EntityType.ToString(), *associatedSoftClassReference->GetAssetName(), *DISMapping.DISEntity.GetAssetName());
					}

					DISClassMappings.Add(EntityType, DISMapping.DISEntity);
				}
			}
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
	else
	{
		UE_LOG(LogDISEntityManager, Error, TEXT("No DIS Class Enum Mapping has been set within the Distributed Game Manager actor!"));
	}

}

void UDISEntityManager::Tick(float DeltaTime)
{
	for (const TPair<FEntityID, AActor*>& Pair : DISActorMappings)
	{
		if (IsValid(Pair.Value))
		{
			UDISReceiveComponent* DISComponent = IDISInterface::Execute_GetActorDISReceiveComponent(Pair.Value);

			if (DISComponent)
			{
				DISComponent->DoDeadReckoning(DeltaTime);
			}
			else
			{
				UE_LOG(LogDISEntityManager, Warning, TEXT("Cannot find DISComponent on entity %s"), *Pair.Value->GetName())
			}
		}
		else
		{
			UE_LOG(LogDISEntityManager, Error, TEXT("Encountered null reference within DISActorMapping! Check C++ side usage of DISActorMapping to verify using properly!"));
		}
	}
}

void UDISEntityManager::HandleOnDISEntityDestroyed(AActor* DestroyedActor)
{
	bool anyRemoved = false;

	//Remove the actor from the dis entity mapping
	UDISReceiveComponent* DISComponent = IDISInterface::Execute_GetActorDISReceiveComponent(DestroyedActor);

	if (DISComponent != nullptr)
	{
		anyRemoved = RemoveDISEntityFromMap(DISComponent->EntityID);
	}

	if (!anyRemoved)
	{
		UE_LOG(LogDISEntityManager, Error, TEXT("Failed to remove %s from the Entity Map!"), *DestroyedActor->GetName());
	}
}

void UDISEntityManager::HandleEntityStatePDU(FEntityStatePDU EntityStatePDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	if (validGameManager && EntityStatePDUIn.ExerciseID == DistributedGameManager->ExerciseID)
	{
		//Find associated actor in the DISActorMappings map -- If actor does not exist spawn one
		auto associatedActor = DISActorMappings.Find(EntityStatePDUIn.EntityID);
		if (associatedActor != nullptr && *associatedActor != nullptr)
		{
			//If an actor was found, relay information to the associated component
			UDISReceiveComponent* DISComponent = IDISInterface::Execute_GetActorDISReceiveComponent(*associatedActor);

			if (DISComponent != nullptr)
			{
				DISComponent->HandleEntityStatePDU(EntityStatePDUIn);
			}
		}
		else
		{
			//Check if the entity has been deactivated -- Entity is deactivated if the 23rd bit of the Entity Appearance value is set
			if (EntityStatePDUIn.EntityAppearance.IsDeactivated)
			{
				UE_LOG(LogDISEntityManager, Log, TEXT("Received Entity State PDU with a Deactivated Entity Appearance for an entity that is not in the level. Ignoring the PDU. Entity marking: %s"), *EntityStatePDUIn.Marking);
				return;
			}

			SpawnNewEntityFromEntityState(EntityStatePDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleEntityStateUpdatePDU(FEntityStateUpdatePDU EntityStateUpdatePDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	if (validGameManager && EntityStateUpdatePDUIn.ExerciseID == DistributedGameManager->ExerciseID)
	{
		// NOTE: Entity State Update PDUs do not contain an Entity Type, so we cannot spawn an entity from one

		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(EntityStateUpdatePDUIn.EntityID);

		if (DISComponent != nullptr)
		{
			DISComponent->HandleEntityStateUpdatePDU(EntityStateUpdatePDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleFirePDU(FFirePDU FirePDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	if (validGameManager && FirePDUIn.ExerciseID == DistributedGameManager->ExerciseID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(FirePDUIn.FiringEntityID);

		if (DISComponent != nullptr)
		{
			DISComponent->HandleFirePDU(FirePDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleDetonationPDU(FDetonationPDU DetonationPDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	if (validGameManager && DetonationPDUIn.ExerciseID == DistributedGameManager->ExerciseID)
	{
		if (DetonationPDUIn.MunitionEntityID == FEntityID())
		{
			//DetonationPDU Munition ID is set to NO_SPECIFIC_ENTITY. Call a generic handle.
			OnNoSpecificEntityDetonationPDUReceived.Broadcast(DetonationPDUIn);
		}
		else
		{
			//Get associated DISComponent and relay information
			UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(DetonationPDUIn.MunitionEntityID);

			if (DISComponent != nullptr)
			{
				DISComponent->HandleDetonationPDU(DetonationPDUIn);
			}
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleRemoveEntityPDU(FRemoveEntityPDU RemoveEntityPDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	//Verify that we are the appropriate sim to handle the RemoveEntityPDU
	if (validGameManager && RemoveEntityPDUIn.ExerciseID == DistributedGameManager->ExerciseID
		&& RemoveEntityPDUIn.ReceivingEntityID.Site == DistributedGameManager->SiteID
		&& RemoveEntityPDUIn.ReceivingEntityID.Application == DistributedGameManager->ApplicationID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(RemoveEntityPDUIn.ReceivingEntityID);

		if (DISComponent != nullptr)
		{
			DISComponent->HandleRemoveEntityPDU(RemoveEntityPDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleStopFreezePDU(FStopFreezePDU StopFreezePDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	//Verify that we are the appropriate sim to handle the StopFreezePDU
	if (validGameManager && StopFreezePDUIn.ExerciseID == DistributedGameManager->ExerciseID
		&& StopFreezePDUIn.ReceivingEntityID.Site == DistributedGameManager->SiteID
		&& StopFreezePDUIn.ReceivingEntityID.Application == DistributedGameManager->ApplicationID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(StopFreezePDUIn.ReceivingEntityID);

		if (DISComponent != nullptr)
		{
			DISComponent->HandleStopFreezePDU(StopFreezePDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleStartResumePDU(FStartResumePDU StartResumePDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	//Verify that we are the appropriate sim to handle the StartResumePDU
	if (validGameManager && StartResumePDUIn.ExerciseID == DistributedGameManager->ExerciseID
		&& StartResumePDUIn.ReceivingEntityID.Site == DistributedGameManager->SiteID
		&& StartResumePDUIn.ReceivingEntityID.Application == DistributedGameManager->ApplicationID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(StartResumePDUIn.ReceivingEntityID);

		if (DISComponent != nullptr)
		{
			DISComponent->HandleStartResumePDU(StartResumePDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleElectromagneticEmissionsPDU(FElectromagneticEmissionsPDU ElectromagneticEmissionsPDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	//Verify that we are the appropriate sim to handle the ElectromagneticEmissionsPDUIn
	if (validGameManager && ElectromagneticEmissionsPDUIn.ExerciseID == DistributedGameManager->ExerciseID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(ElectromagneticEmissionsPDUIn.EmittingEntityID);

		if (DISComponent != nullptr)
		{
			DISComponent->HandleElectromagneticEmissionsPDU(ElectromagneticEmissionsPDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleDesignatorPDU(FDesignatorPDU DesignatorPDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	//Verify that we are the appropriate sim to handle the DesignatorPDUIn
	if (validGameManager && DesignatorPDUIn.ExerciseID == DistributedGameManager->ExerciseID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(DesignatorPDUIn.DesignatingEntityID);

		if (DISComponent != nullptr)
		{
			DISComponent->HandleDesignatorPDU(DesignatorPDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::HandleSignalPDU(FSignalPDU SignalPDUIn)
{
	bool validGameManager = DistributedGameManager.IsValid();

	//Verify that we are the appropriate sim to handle the ElectromagneticEmissionsPDUIn
	if (validGameManager && SignalPDUIn.ExerciseID == DistributedGameManager->ExerciseID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(SignalPDUIn.EntityID);

		if (DISComponent != nullptr)
		{
			DISComponent->HandleSignalPDU(SignalPDUIn);
		}
	}
	else if (!validGameManager)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid DistributedGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::SpawnNewEntityFromEntityState(FEntityStatePDU EntityStatePDUIn)
{
	auto associatedSoftClassReference = DISClassMappings.Find(EntityStatePDUIn.EntityType);
	UClass* associatedClass = nullptr;

	//If an actor was not found, check to see if there is a wildcard mapping -- else, load the found actor
	if (associatedSoftClassReference == nullptr)
	{
		TMap<FEntityType, TSoftClassPtr<AActor>> FilledWildcardMappings;

		for (const TPair<FEntityType, TSoftClassPtr<AActor>>& Pair : WildcardMappings)
		{
			FEntityType FilledKey = FEntityType(Pair.Key).FillWildcards(EntityStatePDUIn.EntityType);

			//Check to see if there is an associated actor for the wildcard already
			TSoftClassPtr<AActor>* existingWildcardReference = FilledWildcardMappings.Find(FilledKey);

			if (existingWildcardReference != nullptr && *existingWildcardReference != nullptr)
			{
				UE_LOG(LogDISEntityManager, Warning, TEXT("Multiple wildcards found that can match %s and is currently linked to %s. This wildcard will now point to: %s"),
					*EntityStatePDUIn.EntityType.ToString(), *existingWildcardReference->GetAssetName(), *Pair.Value.GetAssetName());
			}

			FilledWildcardMappings.Add(FilledKey, Pair.Value);
		}

		//If a wildcard matches, load the associated class
		auto NewSoftClassRef = FilledWildcardMappings.Find(EntityStatePDUIn.EntityType);
		if (NewSoftClassRef != nullptr)
		{
			associatedClass = NewSoftClassRef->LoadSynchronous();

			if (associatedClass == nullptr)
			{
				UE_LOG(LogDISEntityManager, Warning, TEXT("Mapping found, but points to a null class for the enumeration of: %s. Received packet had a DIS Marking of: %s"), *EntityStatePDUIn.EntityType.ToString(), *EntityStatePDUIn.Marking);
				return;
			}
		}
	}
	else
	{
		associatedClass = associatedSoftClassReference->LoadSynchronous();

		if (associatedClass == nullptr)
		{
			UE_LOG(LogDISEntityManager, Warning, TEXT("Mapping points to a null class for the enumeration of: %s. Received packet had a DIS Marking of: %s"), *EntityStatePDUIn.EntityType.ToString(), *EntityStatePDUIn.Marking);
			return;
		}
	}

	//If an actor has been found, spawn one and relay information to the associated component
	if (associatedClass != nullptr)
	{
		FVector spawnLocation;
		FRotator spawnRotation;
		UDIS_BPFL::GetUnrealLocationAndRotationFromEntityStatePdu(EntityStatePDUIn, GeoReferencingSystem, spawnLocation, spawnRotation);

		FTransform spawnTransform = FTransform(spawnRotation, spawnLocation);

		//Defer spawning of the actor. Allows an uncompleted actor reference to be used to add a tag to prior to finishing spawning of the actor.
		AActor* spawnedActor = WorldRef->SpawnActorDeferred<AActor>(associatedClass, spawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		FInitialDISConditions initialDISConditions = FInitialDISConditions(EntityStatePDUIn, true);
		//Store the initial received ESPDU -- This gets used by the DISReceiveComponents later to set initial conditions when initializing themselves
		InitialEntityConditions.Add(spawnedActor, initialDISConditions);

		UGameplayStatics::FinishSpawningActor(spawnedActor, spawnTransform);

		if (spawnedActor != nullptr)
		{
			//Add actor to the map
			AddDISEntityToMap(EntityStatePDUIn.EntityID, spawnedActor);
			spawnedActor->OnDestroyed.AddDynamic(this, &UDISEntityManager::HandleOnDISEntityDestroyed);

			//Get DIS Component of the newly spawned actor
			UDISReceiveComponent* DISComponent = IDISInterface::Execute_GetActorDISReceiveComponent(spawnedActor);

			if (DISComponent != nullptr)
			{
				DISComponent->SpawnedFromNetwork = true;
				DISComponent->HandleEntityStatePDU(EntityStatePDUIn);
			}
		}
	}
	else
	{
		//Otherwise notify the user that no such mapping exists
		UE_LOG(LogDISEntityManager, Warning, TEXT("No mapping exists between an actor and the DIS enumeration of: %s. Received packet had a DIS Marking of: %s"), *EntityStatePDUIn.EntityType.ToString(), *EntityStatePDUIn.Marking);
	}
}

UDISReceiveComponent* UDISEntityManager::GetAssociatedDISComponent(FEntityID EntityIDIn)
{
	UDISReceiveComponent* DISComponent = nullptr;

	//Find associated actor in the DISActorMappings map
	auto associatedActor = DISActorMappings.Find(EntityIDIn);
	if (associatedActor != nullptr && *associatedActor != nullptr)
	{
		//If an actor was found, relay information to the associated component
		DISComponent = IDISInterface::Execute_GetActorDISReceiveComponent(*associatedActor);
	}

	return DISComponent;
}

bool UDISEntityManager::AddDISEntityToMap(FEntityID EntityIDToAdd, AActor* EntityToAdd)
{
	bool successful = false;

	if (!EntityToAdd)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Given Game Object to add to DIS Entity ID map was null. Skipping adding it..."));
		return successful;
	}

	//Check to see if there is an associated actor for the entity ID already
	auto associatedActor = DISActorMappings.Find(EntityIDToAdd);
	if (associatedActor != nullptr && *associatedActor != nullptr)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("A DIS Entity ID mapping already exists for %s and is linked to %s. This entity ID will now point to: %s"), *EntityIDToAdd.ToString(), *(*associatedActor)->GetFName().ToString(), *EntityToAdd->GetFName().ToString());
	}

	DISActorMappings.Add(EntityIDToAdd, EntityToAdd);

	successful = true;
	return successful;
}

bool UDISEntityManager::RemoveDISEntityFromMap(FEntityID EntityIDToRemove)
{
	const int AmountRemoved = DISActorMappings.Remove(EntityIDToRemove);
	return (AmountRemoved > 0);
}