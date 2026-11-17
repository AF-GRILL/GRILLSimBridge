// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAReceiveComponent.h"

//Project headers
#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAObjectData.h"

//Unreal Engine headers
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/Class.h"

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
			HlaObjectData = conditions.ObjectClassData.Get();
			if (HlaObjectData)
			{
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
		HlaObjectData->OnObjectRemoved.RemoveDynamic(this, &UHLAReceiveComponent::HandleObjectRemoved);
		HlaObjectData->OnReceivedDirectedInteraction.RemoveDynamic(this, &UHLAReceiveComponent::HandleDirectedInteraction);
	}
}

void UHLAReceiveComponent::HandleObjectRemoved()
{
	if (HlaObjectData && GetOwner())
	{
		GetOwner()->Destroy();
	}
}
