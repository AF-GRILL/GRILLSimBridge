// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DIS/DISEntityManager.h"

//Project headers
#include "SimBridgeGameManager.h"
#include "DIS/DIS_BPFL.h"
#include "DIS/DISInterface.h"
#include "DIS/DISReceiveComponent.h"
#include "DIS/PDUProcessor.h"

//Unreal Engine headers
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GeoReferencingSystem.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(LogDISEntityManager);

void UDISEntityManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UDISEntityManager::Deinitialize()
{
	Super::Deinitialize();
}

void UDISEntityManager::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	GeoReferencingSystem = AGeoReferencingSystem::GetGeoReferencingSystem(Cast<UObject>(&InWorld));
	PduProcessor = GetWorld()->GetGameInstance()->GetSubsystem<UPDUProcessor>();
	BindAllPduProcessorEvents();
	PduProcessor->BindAllUdpSubsystemEvents();

	if (ASimBridgeGameManager* SimBridgeGameManager = ASimBridgeGameManager::GetSimBridgeGameManager(Cast<UObject>(&InWorld)))
	{
		SimBridgeGameManager->OnDISExerciseIDUpdated.AddDynamic(this, &UDISEntityManager::HandleDISExerciseIDUpdated);
		SimBridgeGameManager->OnDISSiteIDUpdated.AddDynamic(this, &UDISEntityManager::HandleDISSiteIDUpdated);
		SimBridgeGameManager->OnDISApplicationIDUpdated.AddDynamic(this, &UDISEntityManager::HandleDISApplicationIDUpdated);

		ExerciseID = SimBridgeGameManager->GetExerciseID();
		SiteID = SimBridgeGameManager->GetSiteID();
		ApplicationID = SimBridgeGameManager->GetApplicationID();

		if (SimBridgeGameManager->DISEnumerationMappings)
		{
			SetupDISClassMappings(SimBridgeGameManager->DISEnumerationMappings->DISClassEnumArray);
		}
		else
		{
			UE_LOG(LogDISEntityManager, Error, TEXT("No DIS Enumeration Mapping has been set within the SimBridge Game Manager actor!"));
		}
	}
	else
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("Invalid SimBridgeGameManager. Please make sure one is in the world."));
	}
}

void UDISEntityManager::OnWorldEndPlay(UWorld& InWorld)
{
	Super::OnWorldEndPlay(InWorld);

	UnbindAllPduProcessorEvents();
}

void UDISEntityManager::SetupDISClassMappings(TArray<FDISClassEnumStruct> DISClassEnumArray)
{
	//Initialize DISClassMappings from the loaded settings
	for (const FDISClassEnumStruct& DISMapping : DISClassEnumArray)
	{
		for (const FEntityType& EntityType : DISMapping.AssociatedDISEnumerations)
		{
			//Store wildcards and non-wildcards separately				
			if (EntityType.HasWildcards())
			{
				//Check to see if there is an associated actor for the wildcard already
				TSoftClassPtr<AActor>* existingWildcardReference = WildcardMappings.Find(EntityType);

				if (existingWildcardReference && *existingWildcardReference)
				{
					UE_LOG(LogDISEntityManager, Warning, TEXT("A wildcard mapping already exists for %s and is currently linked to %s. This wildcard will now point to: %s"),
						*EntityType.ToString(), *existingWildcardReference->GetAssetName(), *DISMapping.DISEntity.GetAssetName());
				}

				WildcardMappings.Add(EntityType, DISMapping.DISEntity);
			}
			else
			{
				//Check to see if there is an associated actor for the entity type already
				TSoftClassPtr<AActor>* associatedSoftClassReference = DISClassMappings.Find(EntityType);

				if (associatedSoftClassReference && *associatedSoftClassReference)
				{
					UE_LOG(LogDISEntityManager, Warning, TEXT("A DIS Enumeration mapping already exists for %s and is linked to %s. This enumeration will now point to: %s"),
						*EntityType.ToString(), *associatedSoftClassReference->GetAssetName(), *DISMapping.DISEntity.GetAssetName());
				}

				DISClassMappings.Add(EntityType, DISMapping.DISEntity);
			}
		}
	}
}

void UDISEntityManager::HandleDISExerciseIDUpdated(int32 NewExerciseID)
{
	ExerciseID = NewExerciseID;
}

void UDISEntityManager::HandleDISSiteIDUpdated(int32 NewSiteID)
{
	SiteID = NewSiteID;
}

void UDISEntityManager::HandleDISApplicationIDUpdated(int32 NewApplicationID)
{
	ApplicationID = NewApplicationID;
}

void UDISEntityManager::BindAllPduProcessorEvents()
{
	PduProcessor->OnEntityStatePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleEntityStatePDU);
	PduProcessor->OnEntityStateUpdatePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleEntityStateUpdatePDU);
	PduProcessor->OnFirePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleFirePDU);
	PduProcessor->OnDetonationPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleDetonationPDU);
	PduProcessor->OnRemoveEntityPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleRemoveEntityPDU);
	PduProcessor->OnStopFreezePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleStopFreezePDU);
	PduProcessor->OnStartResumePDUProcessed.AddDynamic(this, &UDISEntityManager::HandleStartResumePDU);
	PduProcessor->OnElectromagneticEmissionsPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleElectromagneticEmissionsPDU);
	PduProcessor->OnDesignatorPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleDesignatorPDU);
	PduProcessor->OnSignalPDUProcessed.AddDynamic(this, &UDISEntityManager::HandleSignalPDU);
}

void UDISEntityManager::UnbindAllPduProcessorEvents()
{
	PduProcessor->OnEntityStatePDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleEntityStatePDU);
	PduProcessor->OnEntityStateUpdatePDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleEntityStateUpdatePDU);
	PduProcessor->OnFirePDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleFirePDU);
	PduProcessor->OnDetonationPDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleDetonationPDU);
	PduProcessor->OnRemoveEntityPDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleRemoveEntityPDU);
	PduProcessor->OnStopFreezePDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleStopFreezePDU);
	PduProcessor->OnStartResumePDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleStartResumePDU);
	PduProcessor->OnElectromagneticEmissionsPDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleElectromagneticEmissionsPDU);
	PduProcessor->OnDesignatorPDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleDesignatorPDU);
	PduProcessor->OnSignalPDUProcessed.RemoveDynamic(this, &UDISEntityManager::HandleSignalPDU);
}

void UDISEntityManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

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

TStatId UDISEntityManager::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDISEntityManager, STATGROUP_Tickables);
}

void UDISEntityManager::HandleOnDISEntityDestroyed(AActor* DestroyedActor)
{
	bool anyRemoved = false;

	//Remove the actor from the dis entity mapping
	UDISReceiveComponent* DISComponent = IDISInterface::Execute_GetActorDISReceiveComponent(DestroyedActor);

	if (DISComponent)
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
	if (EntityStatePDUIn.ExerciseID == ExerciseID)
	{
		//Find associated actor in the DISActorMappings map -- If actor does not exist spawn one
		auto associatedActor = DISActorMappings.Find(EntityStatePDUIn.EntityID);
		if (associatedActor && *associatedActor)
		{
			//If an actor was found, relay information to the associated component
			UDISReceiveComponent* DISComponent = IDISInterface::Execute_GetActorDISReceiveComponent(*associatedActor);

			if (DISComponent)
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
}

void UDISEntityManager::HandleEntityStateUpdatePDU(FEntityStateUpdatePDU EntityStateUpdatePDUIn)
{
	if (EntityStateUpdatePDUIn.ExerciseID == ExerciseID)
	{
		// NOTE: Entity State Update PDUs do not contain an Entity Type, so we cannot spawn an entity from one

		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(EntityStateUpdatePDUIn.EntityID);

		if (DISComponent)
		{
			DISComponent->HandleEntityStateUpdatePDU(EntityStateUpdatePDUIn);
		}
	}
}

void UDISEntityManager::HandleFirePDU(FFirePDU FirePDUIn)
{
	if (FirePDUIn.ExerciseID == ExerciseID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(FirePDUIn.FiringEntityID);

		if (DISComponent)
		{
			DISComponent->HandleFirePDU(FirePDUIn);
		}
	}
}

void UDISEntityManager::HandleDetonationPDU(FDetonationPDU DetonationPDUIn)
{
	if (DetonationPDUIn.ExerciseID == ExerciseID)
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

			if (DISComponent)
			{
				DISComponent->HandleDetonationPDU(DetonationPDUIn);
			}
		}
	}
}

void UDISEntityManager::HandleRemoveEntityPDU(FRemoveEntityPDU RemoveEntityPDUIn)
{
	//Verify that we are the appropriate sim to handle the RemoveEntityPDU
	if (RemoveEntityPDUIn.ExerciseID == ExerciseID
		&& RemoveEntityPDUIn.ReceivingEntityID.Site == SiteID
		&& RemoveEntityPDUIn.ReceivingEntityID.Application == ApplicationID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(RemoveEntityPDUIn.ReceivingEntityID);

		if (DISComponent)
		{
			DISComponent->HandleRemoveEntityPDU(RemoveEntityPDUIn);
		}
	}
}

void UDISEntityManager::HandleStopFreezePDU(FStopFreezePDU StopFreezePDUIn)
{
	//Verify that we are the appropriate sim to handle the StopFreezePDU
	if (StopFreezePDUIn.ExerciseID == ExerciseID && StopFreezePDUIn.ReceivingEntityID.Site == SiteID && StopFreezePDUIn.ReceivingEntityID.Application == ApplicationID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(StopFreezePDUIn.ReceivingEntityID);

		if (DISComponent)
		{
			DISComponent->HandleStopFreezePDU(StopFreezePDUIn);
		}
	}
}

void UDISEntityManager::HandleStartResumePDU(FStartResumePDU StartResumePDUIn)
{
	//Verify that we are the appropriate sim to handle the StartResumePDU
	if (StartResumePDUIn.ExerciseID == ExerciseID && StartResumePDUIn.ReceivingEntityID.Site == SiteID && StartResumePDUIn.ReceivingEntityID.Application == ApplicationID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(StartResumePDUIn.ReceivingEntityID);

		if (DISComponent)
		{
			DISComponent->HandleStartResumePDU(StartResumePDUIn);
		}
	}
}

void UDISEntityManager::HandleElectromagneticEmissionsPDU(FElectromagneticEmissionsPDU ElectromagneticEmissionsPDUIn)
{
	//Verify that we are the appropriate sim to handle the ElectromagneticEmissionsPDUIn
	if (ElectromagneticEmissionsPDUIn.ExerciseID == ExerciseID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(ElectromagneticEmissionsPDUIn.EmittingEntityID);

		if (DISComponent)
		{
			DISComponent->HandleElectromagneticEmissionsPDU(ElectromagneticEmissionsPDUIn);
		}
	}
}

void UDISEntityManager::HandleDesignatorPDU(FDesignatorPDU DesignatorPDUIn)
{
	//Verify that we are the appropriate sim to handle the DesignatorPDUIn
	if (DesignatorPDUIn.ExerciseID == ExerciseID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(DesignatorPDUIn.DesignatingEntityID);

		if (DISComponent)
		{
			DISComponent->HandleDesignatorPDU(DesignatorPDUIn);
		}
	}
}

void UDISEntityManager::HandleSignalPDU(FSignalPDU SignalPDUIn)
{
	//Verify that we are the appropriate sim to handle the ElectromagneticEmissionsPDUIn
	if (SignalPDUIn.ExerciseID == ExerciseID)
	{
		//Get associated DISComponent and relay information
		UDISReceiveComponent* DISComponent = GetAssociatedDISComponent(SignalPDUIn.EntityID);

		if (DISComponent)
		{
			DISComponent->HandleSignalPDU(SignalPDUIn);
		}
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

			if (existingWildcardReference && *existingWildcardReference)
			{
				UE_LOG(LogDISEntityManager, Warning, TEXT("Multiple wildcards found that can match %s and is currently linked to %s. This wildcard will now point to: %s"),
					*EntityStatePDUIn.EntityType.ToString(), *existingWildcardReference->GetAssetName(), *Pair.Value.GetAssetName());
			}

			FilledWildcardMappings.Add(FilledKey, Pair.Value);
		}

		//If a wildcard matches, load the associated class
		auto NewSoftClassRef = FilledWildcardMappings.Find(EntityStatePDUIn.EntityType);
		if (NewSoftClassRef)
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
	if (associatedClass)
	{
		FVector spawnLocation;
		FRotator spawnRotation;
		UDIS_BPFL::GetUnrealLocationAndRotationFromEntityStatePdu(EntityStatePDUIn, GeoReferencingSystem, spawnLocation, spawnRotation);

		FTransform spawnTransform = FTransform(spawnRotation, spawnLocation);

		//Defer spawning of the actor. Allows an uncompleted actor reference to be used to add a tag to prior to finishing spawning of the actor.
		AActor* spawnedActor = GetWorld()->SpawnActorDeferred<AActor>(associatedClass, spawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		if (spawnedActor)
		{
			FInitialDISConditions initialDISConditions = FInitialDISConditions(EntityStatePDUIn, true);
			//Store the initial received ESPDU -- This gets used by the DISReceiveComponents later to set initial conditions when initializing themselves
			InitialEntityConditions.Add(spawnedActor, initialDISConditions);

			UGameplayStatics::FinishSpawningActor(spawnedActor, spawnTransform);

			//Add actor to the map
			AddDISEntityToMap(EntityStatePDUIn.EntityID, spawnedActor);
			spawnedActor->OnDestroyed.AddDynamic(this, &UDISEntityManager::HandleOnDISEntityDestroyed);

			//Get DIS Component of the newly spawned actor
			UDISReceiveComponent* DISComponent = IDISInterface::Execute_GetActorDISReceiveComponent(spawnedActor);

			//Once the component and its associated actor are fully set up, broadcast the received entity state event
			if (DISComponent)
			{
				DISComponent->OnReceivedEntityStatePDU.Broadcast(EntityStatePDUIn);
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
	if (associatedActor && *associatedActor)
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
	if (associatedActor && *associatedActor)
	{
		UE_LOG(LogDISEntityManager, Warning, TEXT("A DIS Entity ID mapping already exists for %s and is linked to %s. This entity ID will now point to: %s"),
			*EntityIDToAdd.ToString(), *(*associatedActor)->GetFName().ToString(), *EntityToAdd->GetFName().ToString());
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