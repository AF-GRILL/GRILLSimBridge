// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAReceiveComponent.h"
#include "HLA/HLAValue.h"
#include "HLA/HLAObjectClassData.h"
#include "HLA/HLAInteractionData.h"
#include "HLA/HLAFederateSubsystem.h"

DEFINE_LOG_CATEGORY(LogHLAReceiveComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLAReceiveComponent::UHLAReceiveComponent()
{
	bWantsInitializeComponent = true;
	PrimaryComponentTick.bCanEverTick = true;
}

void UHLAReceiveComponent::InitializeComponent()
{
	Super::InitializeComponent();

	UHLAFederateSubsystem* hlaFedSubsystem = GetWorld()->GetSubsystem<UHLAFederateSubsystem>();

	if (IsValid(hlaFedSubsystem))
	{
		FInitialHLAConditions conditions;
		if (hlaFedSubsystem->InitialEntityConditions.RemoveAndCopyValue(GetOwner(), conditions))
		{
			SpawnedFromNetwork = conditions.SpawnedFromNetwork;
			HlaObjectData = conditions.ObjectClassData.Get();
			if (HlaObjectData)
			{
				HlaObjectData->OnAttributeUpdated.AddDynamic(this, &UHLAReceiveComponent::HandleAttributeUpdate);
				HlaObjectData->OnObjectRemoved.AddDynamic(this, &UHLAReceiveComponent::HandleObjectRemoved);
				HlaObjectData->OnReceivedDirectedInteraction.AddDynamic(this, &UHLAReceiveComponent::HandleDirectedInteraction);
			}
		}
	}
}

// Called when the game starts
void UHLAReceiveComponent::BeginPlay()
{
	Super::BeginPlay();
}

// Called every frame
void UHLAReceiveComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UHLAReceiveComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (HlaObjectData)
	{
		HlaObjectData->OnAttributeUpdated.RemoveDynamic(this, &UHLAReceiveComponent::HandleAttributeUpdate);
		HlaObjectData->OnObjectRemoved.RemoveDynamic(this, &UHLAReceiveComponent::HandleObjectRemoved);
		HlaObjectData->OnReceivedDirectedInteraction.RemoveDynamic(this, &UHLAReceiveComponent::HandleDirectedInteraction);
	}
}

void UHLAReceiveComponent::HandleObjectRemoved()
{
	if (SpawnedFromNetwork && GetOwner())
	{
		GetOwner()->Destroy();
	}
}

void UHLAReceiveComponent::HandleAttributeUpdate(const FString& AttributeName, const FString& AttributeDataType, UHLAValue* DecodedValue)
{
	//TODO: Should we update/store anything about the attributes on the component end prior to broadcasting?
	OnReceivedAttributeUpdate.Broadcast(AttributeName, AttributeDataType, DecodedValue);
}

void UHLAReceiveComponent::HandleDirectedInteraction(UHLAInteractionData* DirectedInteraction)
{
	OnReceivedDirectedInteraction.Broadcast(DirectedInteraction);
}
