// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAReceiveComponent.h"

#include "Kismet/GameplayStatics.h"
#include "HLA/HLAFederateSubsystem.h"

DEFINE_LOG_CATEGORY(LogHLAReceiveComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLAReceiveComponent::UHLAReceiveComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHLAReceiveComponent::InitializeComponent()
{
	Super::InitializeComponent();

	UHLAFederateSubsystem* HlaFedSubsystem = GetWorld()->GetSubsystem<UHLAFederateSubsystem>();

	if (IsValid(HlaFedSubsystem))
	{
		auto const* FoundInitConditions = HlaFedSubsystem->InitialEntityConditions.Find(GetOwner());
		if (FoundInitConditions)
		{
			FInitialHLAConditions initHLAConditions = *FoundInitConditions;
			SpawnedFromNetwork = initHLAConditions.SpawnedFromNetwork;

			HlaObjectInstanceHandle = &initHLAConditions.HlaObjectInstanceHandle;

			HlaFedSubsystem->InitialEntityConditions.Remove(GetOwner());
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

void UHLAReceiveComponent::IntializeHandles()
{
}

void UHLAReceiveComponent::HandleAttributeUpdate()
{

}
