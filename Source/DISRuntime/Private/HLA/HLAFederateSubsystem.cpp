// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAReceiveComponent.h"
#include "HLA/HLAInterface.h"

DEFINE_LOG_CATEGORY(LogFederateSubsystem);

void UHLAFederateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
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
}

void UHLAFederateSubsystem::AddObjectHandleActorMapping(ObjectClassHandle RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor)
{
	//TODO: Move reference for RTI Subsystem here and get object handle from inside of this class. Make it a class wide variable rather than just setup within this function
	
	//Check to see if there is an associated actor for the wildcard already
	TSoftClassPtr<AActor>* existingHandleReference = ObjectHandleClassMap.Find(&RtiObjectClassName);

	if (existingHandleReference != nullptr && *existingHandleReference != nullptr)
	{
		//UE_LOG(LogFederateSubsystem, Warning, TEXT("An object handle mapping already exists for %s and is currently linked to %s. This object handle will now point to: %s"), *EntityType.ToString(), *existingHandleReference->GetAssetName(), *AssociatedActor.GetAssetName());
	}

	ObjectHandleClassMap.Add(&RtiObjectClassName, AssociatedActor);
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