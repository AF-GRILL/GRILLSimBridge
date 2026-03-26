// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAReceiveComponent.h"
#include "HLA/HLAInterface.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFomManager.h"
#include "HLA/HLATypeDecoder.h"
#include "DistributedGameManager.h"

DEFINE_LOG_CATEGORY(LogFederateSubsystem);

using namespace rti1516_2025;

void UHLAFederateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FederateAmbassador = new UHLAFederateAmbassador(this);
	FomManager = new UHLAFomManager();
	//TODO: Load XML (or multiple XMLs) into Registry. Probably want this to be a project setting or something of the sorts for user to set it in the editor.
	FomManager->LoadFomXmlIntoRegistry("C:\\Users\\huggy\\Desktop\\RPR_FOM_v3.0_1516-2010.xml");
	if (FomManager->Registry)
	{
		Decoder = new UHLATypeDecoder(*FomManager->Registry);
	}

	//TODO: Build HLA Class Name to UE actor map. Probably in "DistributedGameManager" and in a similar way to DISClassEnumMappings. Need a way to tie received Handles to a UE actor when new objects discovered.
}

void UHLAFederateSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UHLAFederateSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	RtiSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UHLARTISubsystem>();

	ADistributedGameManager* DistributedGameManager = ADistributedGameManager::GetDistributedGameManager(Cast<UObject>(&InWorld));
	if (DistributedGameManager)
	{
		if (DistributedGameManager->HLAObjectHandles)
		{
			Setup(DistributedGameManager->HLAObjectHandles->HLAObjectActorArray);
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

void UHLAFederateSubsystem::Setup(TArray<FHLAObjectActorStruct> HLAObjectActorArray)
{
	for (const FHLAObjectActorStruct& HLAMapping : HLAObjectActorArray)
	{
		try
		{
			//TODO: None of this should be performed until the RTI is connected to...
			AddObjectHandleActorMapping(HLAMapping.RtiObjectClassName, HLAMapping.HLAObject);
		}
		catch (const Exception& ex)
		{
			UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Class Handle not initialized due to: %s"), *FString(ex.what().c_str()));
		}
	}
}

void UHLAFederateSubsystem::AddObjectHandleActorMapping(FString RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor)
{
	ObjectClassHandle objectHandle = RtiSubsystem->GetObjectClassHandle(RtiObjectClassName);

	//Check to see if there is an associated actor for the wildcard already
	TSoftClassPtr<AActor>* existingHandleReference = ObjectHandleClassMap.Find(&objectHandle);
	if (existingHandleReference != nullptr && *existingHandleReference != nullptr)
	{
		UE_LOG(LogFederateSubsystem, Warning, TEXT("An object handle mapping already exists for %s and is currently linked to %s. This object handle will now point to: %s"), *RtiObjectClassName, *existingHandleReference->GetAssetName(), *AssociatedActor.GetAssetName());
	}

	ObjectHandleClassMap.Add(&objectHandle, AssociatedActor);
}

void UHLAFederateSubsystem::HandleAttributeUpdate(ObjectInstanceHandle ObjectToUpdate, AttributeHandle AttributeToUpdate, VariableLengthData UpdatedValue)
{
	auto associatedActor = ObjectInstanceActorMap.Find(&ObjectToUpdate);
	if (associatedActor != nullptr && *associatedActor != nullptr)
	{
		//If an actor was found, relay information to the associated component
		UHLAReceiveComponent* HLAComponent = IHLAInterface::Execute_GetActorHLAReceiveComponent(*associatedActor);

		if (HLAComponent != nullptr)
		{
			HLAComponent->HandleAttributeUpdate(AttributeToUpdate, UpdatedValue);
		}
	}
}