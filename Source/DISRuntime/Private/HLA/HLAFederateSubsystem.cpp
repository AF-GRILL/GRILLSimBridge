// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAReceiveComponent.h"
#include "HLA/HLASendComponent.h"
#include "HLA/HLAInterface.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFomManager.h"
#include "HLA/HLATypeDecoder.h"
#include "HLA/HLASubscriptionMappings.h"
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
	RtiSubsystem->OnFederationExecutionUpdated.AddDynamic(this, &UHLAFederateSubsystem::HandleFederationExecutionUpdated);

	if (RtiSubsystem->JoinedExecution)
	{
		HandleFederationExecutionUpdated(true);
	}
}

void UHLAFederateSubsystem::HandleFederationExecutionUpdated(bool InFederationExecution)
{
	if (InFederationExecution && ObjectHandleClassMap.IsEmpty())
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

	if (objectHandle == ObjectClassHandle())
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Class Handle was not found. Actor mapping was not added."));
		return;
	}

	//Try to find the existing actor, and overwrite if necessary
	TSoftClassPtr<AActor>* existingSoftClassReference = ObjectHandleClassMap.Find(objectHandle);

	if (existingSoftClassReference != nullptr && *existingSoftClassReference != nullptr)
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("An object handle mapping already exists for %s and is currently linked to %s. This object handle will now point to: %s"), *RtiObjectClassName, *existingSoftClassReference->GetAssetName(), *AssociatedActor.GetAssetName());
	}

	ObjectHandleClassMap.Add(objectHandle, AssociatedActor);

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
					AttributeHandleMap[newAttributeHandle] = attributeRegistryEntry->second;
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
		//UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to subscribe to object class attributes for object %s due to: %s"), *RtiObjectClassName, *FString(ex.what().c_str()));
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to subscribe to object class attributes for object %s."), *RtiObjectClassName);
	}
}

void UHLAFederateSubsystem::AddInteractionParameterMapping(FString InteractionClassName, TArray<FString> ParametersToSubscribeTo)
{
	InteractionClassHandle interactionHandle;
	try
	{
		interactionHandle = RtiSubsystem->GetInteractionClassHandle(InteractionClassName);
	}
	//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
	catch ([[maybe_unused]] const Exception& ex)
	{
		//UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction Class Handle was not found due to: %s"), *FString(ex.what().c_str()));
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction Class Handle was not found."));
		return;
	}

	if (interactionHandle == InteractionClassHandle())
	{
		UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction Handle was not found. Parameter mappings were not added."));
		return;
	}

	//Load interaction info from the registry
	auto interactionRegistryEntry = FomManager->Registry->Interactions.find(std::string(TCHAR_TO_UTF8(*InteractionClassName)));

	for (const FString& parameterName : ParametersToSubscribeTo)
	{
		try
		{
			ParameterHandle newParameterHandle = RtiSubsystem->GetParameterHandle(interactionHandle, parameterName);

			//Look up interaction parameter in registry and store in map for future decoding 
			if (interactionRegistryEntry != FomManager->Registry->Interactions.end())
			{
				if (const auto& parameterRegistryEntry = interactionRegistryEntry->second.Parameters.find(std::string(TCHAR_TO_UTF8(*parameterName))); parameterRegistryEntry != interactionRegistryEntry->second.Parameters.end())
				{
					ParameterHandleMap[newParameterHandle] = parameterRegistryEntry->second;
				}
			}
		}
		//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
		catch ([[maybe_unused]] const Exception& ex)
		{
			UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction parameter %s for interaction %s was not found due to: %s"), *parameterName, *InteractionClassName, *FString(ex.what().c_str()));
			//UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Interaction parameter %s for interaction %s was not found."), *parameterName, *InteractionClassName);
		}
	}

	//Subscribe to interaction class
	try
	{
		RtiSubsystem->SubscribeInteractionClass(interactionHandle);
	}
	//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
	catch ([[maybe_unused]] const Exception& ex)
	{
		//UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to subscribe to interaction handle %s due to: %s"), *InteractionClassName, *FString(ex.what().c_str()));
		UE_LOG(LogFederateSubsystem, Error, TEXT("Failed to subscribe to interaction handle %s."), *InteractionClassName);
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

void UHLAFederateSubsystem::HandleAttributeUpdate(const ObjectInstanceHandle& ObjectToUpdate, const AttributeHandle& AttributeToUpdate, const VariableLengthData& UpdatedValue)
{
	if (const auto& associatedActor = ObjectInstanceActorMap.Find(ObjectToUpdate); associatedActor != nullptr && *associatedActor != nullptr)
	{
		//If an actor was found, relay information to the associated component
		UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(*associatedActor);

		if (HLAComponent != nullptr)
		{
			try
			{
				const HLAObjectAttribute& attributeRegistryEntry = AttributeHandleMap.FindRef(AttributeToUpdate);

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

TArray<TypeDecoder::HLADecodedValue> UHLAFederateSubsystem::DecodeInteractionParameters(const ParameterHandleValueMap& ParameterValues)
{
	TArray<TypeDecoder::HLADecodedValue> interactionParameterValues;
	for (const auto& parameter : ParameterValues)
	{
		try
		{
			ParameterHandle pHandle = parameter.first;
			VariableLengthData pData = parameter.second;

			const HLAInteractionParameter& parameterRegistryEntry = ParameterHandleMap.FindRef(pHandle);

			TypeDecoder::HLADecodedValue decodedInteraction = Decoder->DecodeParameter(parameterRegistryEntry, pData);
			interactionParameterValues.Add(decodedInteraction);
		}
		catch (std::runtime_error er)
		{
			UE_LOG(LogFederateSubsystem, Error, TEXT("Error when trying to decode received attribute update! Error message: "), *FString(er.what()));
		}
	}

	return interactionParameterValues;
}

void UHLAFederateSubsystem::ReceiveInteraction(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues)
{
	TArray<TypeDecoder::HLADecodedValue> interactionParameterValues = DecodeInteractionParameters(ParameterValues);

	//TODO: Figure out how to pass generic interactions to Unreal Engine for handling. Maybe use the interaction class to figure out what function event to call?
}

void UHLAFederateSubsystem::ReceiveDirectedInteraction(const InteractionClassHandle& InteractionClass, const ObjectInstanceHandle& ObjectInstance, const ParameterHandleValueMap& ParameterValues)
{
	if (const auto& associatedActor = ObjectInstanceActorMap.Find(ObjectInstance); associatedActor != nullptr && *associatedActor != nullptr)
	{
		TArray<TypeDecoder::HLADecodedValue> interactionParameterValues = DecodeInteractionParameters(ParameterValues);

		//If an actor was found, relay information to the associated component
		UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(*associatedActor);

		if (HLAComponent != nullptr)
		{
			HLAComponent->HandleDirectedInteraction(InteractionClass, interactionParameterValues);
		}
	}
}

void UHLAFederateSubsystem::SpawnNewHLAEntity(const ObjectInstanceHandle& NewObjectInstance, const ObjectClassHandle& ObjectClass, std::wstring ObjectInstanceName)
{
	FString objectInstanceName = FString(ObjectInstanceName.c_str());

	UClass* associatedClass = nullptr;

	if (const auto& associatedSoftClassReference = ObjectHandleClassMap.Find(ObjectClass); associatedSoftClassReference != nullptr)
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
			AddHLAEntityToMap(NewObjectInstance, spawnedActor, objectInstanceName);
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
		UE_LOG(LogFederateSubsystem, Warning, TEXT("An HLA object instance handle mapping already exists for %s and is linked to %s. This entity ID will now point to: %s"), *NewObjectInstanceName, *(*associatedActor)->GetFName().ToString(), *NewActor->GetFName().ToString());
	}

	ObjectInstanceActorMap.Add(NewObjectInstanceHandle, NewActor);

	successful = true;
	return successful;
}

bool UHLAFederateSubsystem::RemoveHLAEntityFromMap(const ObjectInstanceHandle* ObjectInstanceToRemove)
{
	const int AmountRemoved = ObjectInstanceActorMap.Remove(*ObjectInstanceToRemove);
	return (AmountRemoved > 0);
}

void UHLAFederateSubsystem::ConnectToRtiAndFederationExecution(FRtiConfiguration RtiConfig, FFederationExecution FedEx)
{
	if (RtiSubsystem && FederateAmbassador)
	{
		RtiSubsystem->ConnectRTI(FederateAmbassador, RtiConfig.GetConfiguration())
			.Next([localRtiSub = RtiSubsystem, localFedEx = FedEx](const bool ConnectionSuccesful)
				{
					AsyncTask(ENamedThreads::GameThread, [localRtiSub, localFedEx, ConnectionSuccesful]()
						{
							if (ConnectionSuccesful)
							{
								localRtiSub->CreateOrJoinFederationExecution(localFedEx.FederationName, localFedEx.FederateType, localFedEx.FederateName, localFedEx.AdditionalFomModules);
							}
						});
				});
	}
}
