// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAReceiveComponent.h"
#include "HLA/HLAInterface.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFomManager.h"
#include "HLA/HLATypeDecoder.h"
#include "HLA/HLATypeDecoderValues.h"
#include "HLA/HLAObjectHandleMappings.h"
#include "DistributedGameManager.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(LogFederateSubsystem);

using namespace rti1516_2025;

void UHLAFederateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FederateAmbassador = MakeShared<HLAFederateAmbassador>(this);
	FomManager = new HLAFomManager();
	if (FomManager->Registry)
	{
		Decoder = new HLATypeDecoder(*FomManager->Registry);
	}
}

void UHLAFederateSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UHLAFederateSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	WorldRef = &InWorld;

	RtiSubsystem = WorldRef->GetGameInstance()->GetSubsystem<UHLARTISubsystem>();
	RtiSubsystem->OnRtiConnectionUpdated.AddDynamic(this, &UHLAFederateSubsystem::HandleRtiConnectionUpdated);

	if (RtiSubsystem->RtiConnected)
	{
		HandleRtiConnectionUpdated(true);
	}
}

void UHLAFederateSubsystem::HandleRtiConnectionUpdated(bool IsConnected)
{
	if (IsConnected && ObjectHandleClassMap.IsEmpty())
	{
		ADistributedGameManager* DistributedGameManager = ADistributedGameManager::GetDistributedGameManager(Cast<UObject>(WorldRef));
		if (DistributedGameManager)
		{
			UHLAObjectHandleMappings* hlaObjectHandles = DistributedGameManager->HLAObjectHandles;
			if (hlaObjectHandles)
			{
				for (const FHLAObjectActorStruct& HLAMapping : hlaObjectHandles->HLAObjectActorArray)
				{
					AddObjectHandleActorMapping(HLAMapping.RtiObjectClassName, HLAMapping.HLAObject, HLAMapping.AttributesToSubscribeTo);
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
		ObjectHandleClassMap.Empty();
	}
}

void UHLAFederateSubsystem::AddFomXmlToRegistry(FString FilePath)
{
	if (!FomManager->LoadFomXmlIntoRegistry(std::string(TCHAR_TO_UTF8(*FilePath))))
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("FOM XML at %s contained an unexpected node structure! Data from it was not have been fully loaded in."), *FilePath);
	}
}

void UHLAFederateSubsystem::AddObjectHandleActorMapping(FString RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor, TArray<FString> AttributesToSubscribeTo)
{
	ObjectClassHandle objectHandle;
	try
	{
		objectHandle = RtiSubsystem->GetObjectClassHandle(RtiObjectClassName);
	}
	//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
	catch ([[maybe_unused]] const Exception& ex)
	{
		//UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Class Handle to Actor mapping was not added due to: %s"), *FString(ex.what().c_str()));
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Class Handle to Actor mapping was not added."));
		return;
	}

	//Try to find the existing actor, and overwrite if necessary
	TSoftClassPtr<AActor>* existingSoftClassReference = ObjectHandleClassMap.Find(&objectHandle);

	if (existingSoftClassReference != nullptr && *existingSoftClassReference != nullptr)
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("An object handle mapping already exists for %s and is currently linked to %s. This object handle will now point to: %s"), *RtiObjectClassName, *existingSoftClassReference->GetAssetName(), *AssociatedActor.GetAssetName());
	}

	ObjectHandleClassMap.Add(&objectHandle, AssociatedActor);

	//Load object info from the registry
	auto objectRegistryEntry = FomManager->Registry->Objects.find(std::string(TCHAR_TO_UTF8(*RtiObjectClassName)));

	//Get all attribute handles that need subscribed to
	AttributeHandleSet attributeHandlesSet = AttributeHandleSet();
	for (const FString& attributeName : AttributesToSubscribeTo)
	{
		try
		{
			AttributeHandle newAttributeHandle = RtiSubsystem->GetAttributeHandle(objectHandle, attributeName);
			attributeHandlesSet.insert(newAttributeHandle);

			//Look up attribute in registry and store in map for future decoding 
			if (objectRegistryEntry != FomManager->Registry->Objects.end())
			{
				if (const auto& attributeRegistryEntry = objectRegistryEntry->second.Attributes.find(std::string(TCHAR_TO_UTF8(*attributeName))); attributeRegistryEntry != objectRegistryEntry->second.Attributes.end())
				{
					AttributeHandleMap[&newAttributeHandle] = attributeRegistryEntry->second;
				}
			}
		}
		//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
		catch ([[maybe_unused]] const Exception& ex)
		{
			//UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Attribute %s for object %s was not subscribed to due to: %s"), *attributeName, *RtiObjectClassName, *FString(ex.what().c_str()));
			UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Attribute %s for object %s was not subscribed to."), *attributeName, *RtiObjectClassName);
		}
	}

	//Subscribe to object attributes
	try
	{
		RtiSubsystem->SubscribeObjectClassAttributes(objectHandle, attributeHandlesSet);
	}
	//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
	catch ([[maybe_unused]] const Exception& ex)
	{
		//UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to subscribe to object class attributes for object %s to due to: %s"), *RtiObjectClassName, *FString(ex.what().c_str()));
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to subscribe to object class attributes for object %s to."), *RtiObjectClassName);
	}
}

void UHLAFederateSubsystem::HandleOnHLAEntityDestroyed(AActor* DestroyedActor)
{
	bool anyRemoved = false;

	//Remove the actor from the dis entity mapping
	UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(DestroyedActor);

	if (HLAComponent != nullptr)
	{
		anyRemoved = RemoveHLAEntityFromMap(HLAComponent->HlaObjectInstanceHandle);
	}

	if (!anyRemoved)
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to remove %s from the Entity Map!"), *DestroyedActor->GetName());
	}
}

void UHLAFederateSubsystem::HandleAttributeUpdate(ObjectInstanceHandle ObjectToUpdate, AttributeHandle AttributeToUpdate, VariableLengthData UpdatedValue)
{
	if (const auto& associatedActor = ObjectInstanceActorMap.Find(&ObjectToUpdate); associatedActor != nullptr && *associatedActor != nullptr)
	{
		//If an actor was found, relay information to the associated component
		UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(*associatedActor);

		if (HLAComponent != nullptr)
		{
			try
			{
				const HLAObjectAttribute& attributeRegistryEntry = AttributeHandleMap.FindRef(&AttributeToUpdate);

				TypeDecoder::HLADecodedValue decodedAttribute = Decoder->DecodeAttribute(attributeRegistryEntry, UpdatedValue);

				HLAComponent->HandleAttributeUpdate(AttributeToUpdate, attributeRegistryEntry.Name, decodedAttribute);
			}
			catch (std::runtime_error er)
			{
				UE_LOG(LogFederateSubsystem, Error, TEXT("Error when trying to decode received attribute update! Error message: "), *FString(er.what()));
			}
		}
	}
}

void UHLAFederateSubsystem::SpawnNewHLAEntity(ObjectInstanceHandle NewObjectInstance, ObjectClassHandle ObjectClass, std::wstring ObjectInstanceName)
{
	FString objectInstanceName = FString(ObjectInstanceName.c_str());
	
	UClass* associatedClass = nullptr;

	if (const auto& associatedSoftClassReference = ObjectHandleClassMap.Find(&ObjectClass); associatedSoftClassReference != nullptr)
	{
		associatedClass = associatedSoftClassReference->LoadSynchronous();

		if (associatedClass == nullptr)
		{
			UE_LOG(LogFederateSubsystem, Warning, TEXT("Mapping points to a null class for the object instance handle of %s"), *objectInstanceName);

			return;
		}
	}

	//If an actor has been found, spawn one and relay information to the associated component
	if (associatedClass != nullptr)
	{
		FTransform spawnTransform = FTransform(FRotator(), FVector());

		//Defer spawning of the actor. Allows an uncompleted actor reference to be used to add a tag to prior to finishing spawning of the actor.
		AActor* spawnedActor = WorldRef->SpawnActorDeferred<AActor>(associatedClass, spawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		FInitialHLAConditions initialHLAConditions = FInitialHLAConditions(NewObjectInstance, true);
		//Store the initial received ESPDU -- This gets used by the DISReceiveComponents later to set initial conditions when initializing themselves
		InitialEntityConditions.Add(spawnedActor, initialHLAConditions);

		UGameplayStatics::FinishSpawningActor(spawnedActor, spawnTransform);

		if (spawnedActor != nullptr)
		{
			//Add actor to the map
			AddHLAEntityToMap(&NewObjectInstance, spawnedActor, objectInstanceName);
			spawnedActor->OnDestroyed.AddDynamic(this, &UHLAFederateSubsystem::HandleOnHLAEntityDestroyed);

			//Get DIS Component of the newly spawned actor
			UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(spawnedActor);

			if (HLAComponent != nullptr)
			{
				HLAComponent->SpawnedFromNetwork = true;
			}
		}
	}
	else
	{
		//Otherwise notify the user that no such mapping exists
		UE_LOG(LogFederateSubsystem, Warning, TEXT("No mapping exists between an actor and the HLA object instance handle of: %s."), *objectInstanceName);
	}
}

bool UHLAFederateSubsystem::AddHLAEntityToMap(ObjectInstanceHandle* NewObjectInstanceHandle, AActor* NewActor, FString NewObjectInstanceName)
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
		UE_LOG(LogFederateSubsystem, Warning, TEXT("An HLA object instance handle mapping already exists for %s and is linked to %s. This entity ID will now point to: %s"), *NewObjectInstanceName, *(*associatedActor)->GetFName().ToString(), *NewActor->GetFName().ToString());
	}

	ObjectInstanceActorMap.Add(NewObjectInstanceHandle, NewActor);

	successful = true;
	return successful;
}

bool UHLAFederateSubsystem::RemoveHLAEntityFromMap(ObjectInstanceHandle* ObjectInstanceToRemove)
{
	const int AmountRemoved = ObjectInstanceActorMap.Remove(ObjectInstanceToRemove);
	return (AmountRemoved > 0);
}

bool UHLAFederateSubsystem::ConnectToRti(FFederateExecution FedEx, FRtiConfiguration RtiConfig)
{
	//TODO: Return whether or not all of this was successful
	if (RtiSubsystem && FederateAmbassador)
	{
		RtiSubsystem->ConnectRTI(FederateAmbassador, RtiConfig.GetConfiguration());
		//TODO: This needs to be in the connect function too do to async...
		RtiSubsystem->CreateOrJoinFederationExecution(FedEx.FederationName, FedEx.FederateType, FedEx.FederateName, FedEx.AdditionalFomModules);
	}

	return false;
}
