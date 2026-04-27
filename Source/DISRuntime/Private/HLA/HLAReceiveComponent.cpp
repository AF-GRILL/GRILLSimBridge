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

void UHLAReceiveComponent::HandleAttributeUpdate(const AttributeHandle& AttributeToUpdate, std::string AttributeName, TypeDecoder::HLADecodedValue DecodedValue)
{
	//TODO: Figure out functionality to give to user for utilizing decoded values and attributes to update... Should any of this be sent to BPs?  --> Eventually end user will have to tell how to decode info....
	std::string decodedValueString = TypeDecoder::DecodedValueToString(DecodedValue);

	if (auto* primitive = TypeDecoder::GetDecodedPrimitive(DecodedValue))
	{
		//Guaranteed to be a simple type... Could just cast to string and pass through
	}
	else if (auto* decodedArray = TypeDecoder::GetDecodedArray(DecodedValue))
	{
		//Could be an array of anything. Structs, primitives...
	}
	else if (auto* decodedStruct = TypeDecoder::GetDecodedStruct(DecodedValue))
	{
		//Contains multiple data types. Primitives, other structs, arrays...
	}
}

void UHLAReceiveComponent::HandleDirectedInteraction(const InteractionClassHandle& InteractionClass, TArray<TypeDecoder::HLADecodedValue> ParameterValues)
{
	//TODO: Figure out how to pass generic interactions to Unreal Engine for handling. Maybe use the interaction class to figure out what function event to call?
}
