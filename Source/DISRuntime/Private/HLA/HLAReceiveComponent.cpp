// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAReceiveComponent.h"
#include "HLA/HLAValue.h"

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

	UHLAFederateSubsystem* hlaFedSubsystem = GetWorld()->GetSubsystem<UHLAFederateSubsystem>();

	if (IsValid(hlaFedSubsystem))
	{
		auto const* foundInitConditions = hlaFedSubsystem->InitialEntityConditions.Find(GetOwner());
		if (foundInitConditions)
		{
			FInitialHLAConditions initHLAConditions = *foundInitConditions;
			SpawnedFromNetwork = initHLAConditions.SpawnedFromNetwork;

			HlaObjectInstanceHandle = &initHLAConditions.HlaObjectInstanceHandle;

			hlaFedSubsystem->InitialEntityConditions.Remove(GetOwner());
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

void UHLAReceiveComponent::HandleAttributeUpdate(const AttributeHandle& AttributeToUpdate, FString AttributeName, UHLAValue* DecodedValue)
{
	//TODO: Utilize given DecodedValue. Probably just pass to user to figure out stuff about...
}

void UHLAReceiveComponent::HandleDirectedInteraction(const InteractionClassHandle& InteractionClass, TArray<UHLAValue*> ParameterValues)
{
	//TODO: Figure out how to pass generic interactions to Unreal Engine for handling. Maybe use the interaction class to figure out what function event to call?
	//TODO: Update to utilize a UHLAInteraction class rather than a UHLAValue
}
