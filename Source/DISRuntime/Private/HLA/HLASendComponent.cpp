// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLASendComponent.h"

//Project headers
#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAObjectData.h"

//Unreal Engine headers
#include "Engine/World.h"

DEFINE_LOG_CATEGORY(LogHLASendComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLASendComponent::UHLASendComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

// Called when the game starts
void UHLASendComponent::BeginPlay()
{
	Super::BeginPlay();
	if (FederateSubsystem = GetWorld()->GetSubsystem<UHLAFederateSubsystem>())
	{
		FederateSubsystem->OnFederateReadyChanged.AddDynamic(this, &UHLASendComponent::HandleFederateReadyChanged);

		if (FederateSubsystem->IsFederateReady())
		{
			HandleFederateReadyChanged(true);
		}
	}
}

// Called every frame
void UHLASendComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UHLASendComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (FederateSubsystem)
	{
		FederateSubsystem->ReleaseOwnedObject(HlaObjectData);
		FederateSubsystem->OnFederateReadyChanged.RemoveDynamic(this, &UHLASendComponent::HandleFederateReadyChanged);

		if (HlaObjectData)
		{
			HlaObjectData->OnReceivedDirectedInteraction.RemoveDynamic(this, &UHLASendComponent::HandleDirectedInteraction);
		}
	}
}

void UHLASendComponent::HandleFederateReadyChanged(bool FederateReady)
{
	if (FederateReady)
	{
		if (HlaObjectData)
		{
			return;
		}

		//Register this object with the Federate Subsystem so it is tracked
		HlaObjectData = FederateSubsystem->RegisterOwnedObject(ObjectClass, AttributesToPublish, DirectedInteractionsToSubscribeTo);
		HlaObjectData->OnReceivedDirectedInteraction.AddDynamic(this, &UHLASendComponent::HandleDirectedInteraction);

		OnFederationJoined.Broadcast();
	}
	else
	{
		FederateSubsystem->ReleaseOwnedObject(HlaObjectData);

		if (HlaObjectData)
		{
			HlaObjectData->OnReceivedDirectedInteraction.RemoveDynamic(this, &UHLASendComponent::HandleDirectedInteraction);
		}

		HlaObjectData = nullptr;
	}
}

void UHLASendComponent::UpdateAttributeValues(TArray<FHLAPropertyData> AttributesToUpdate)
{
	if (HlaObjectData)
	{
		HlaObjectData->UpdateAttributeValues(AttributesToUpdate);
	}
}
