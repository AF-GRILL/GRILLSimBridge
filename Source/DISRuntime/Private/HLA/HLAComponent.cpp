// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAComponent.h"

//Project headers
#include "HLA/HLAObjectData.h"
#include "HLA/HLAInteractionData.h"

//Unreal Engine headers
#include "Engine/World.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY(LogHLAComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLAComponent::UHLAComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

//TODO: This seemingly isn't being called at all...
void UHLAComponent::HandleDirectedInteraction(UHLAInteractionData* DirectedInteraction)
{
	OnReceivedDirectedInteraction.Broadcast(DirectedInteraction);
}

FString UHLAComponent::GetObjectInstanceName()
{
	if (HlaObjectData)
	{
		return HlaObjectData->ObjectInstanceName;
	}

	return FString();
}

UHLAObjectData* UHLAComponent::GetHLAObjectData()
{
	return HlaObjectData;
}
