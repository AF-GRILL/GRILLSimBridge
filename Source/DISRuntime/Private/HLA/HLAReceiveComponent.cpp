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

void UHLAReceiveComponent::HandleAttributeUpdate(const AttributeHandle& AttributeToUpdate, const FString& AttributeName, UHLAValue* DecodedValue)
{
	//TODO: Should we update/store anything about the attributes on the component end prior to broadcasting?
	OnReceivedAttributeUpdate.Broadcast(AttributeName, DecodedValue);
}

void UHLAReceiveComponent::HandleDirectedInteraction(const InteractionClassHandle& InteractionClass, const FString& InteractionClassName, TMap<FString, UHLAValue*> ParameterValues)
{
	FInteractionData interactionToBroadcast = FInteractionData(InteractionClassName, ParameterValues);
	OnReceivedDirectedInteraction.Broadcast(interactionToBroadcast);
}
