// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAReceiveComponent.h"

#include "Kismet/GameplayStatics.h"
#include "HLA/HLARTISubsystem.h"

DEFINE_LOG_CATEGORY(LogHLAReceiveComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLAReceiveComponent::UHLAReceiveComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

// Called when the game starts
void UHLAReceiveComponent::BeginPlay()
{
	Super::BeginPlay();

	UHLARTISubsystem *RtiSubsystem = UGameplayStatics::GetGameInstance(GetWorld())->GetSubsystem<UHLARTISubsystem>();

	try
	{
		//HlaObjectInstanceHandle = std::make_unique<rti1516_2025::ObjectInstanceHandle>(RtiSubsystem->GetObjectInstanceHandle(RtiObjectClassName));
		Initialized = true;
	}
	catch (const Exception& ex)
	{
		UE_LOG(LogHLAReceiveComponent, Error, TEXT("HLA Receive Component initialization failed due to: %s!"), *FString(ex.what().c_str()));
	}
}


// Called every frame
void UHLAReceiveComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UHLAReceiveComponent::IntializeHandles()
{
}

void UHLAReceiveComponent::HandleAttributeUpdate(AttributeHandle AttributeToUpdate, VariableLengthData UpdatedValue)
{
	//TODO: Figure out how to handle attribute updates here. Attribute handles are initialized in Receive Component, but would need to know the specific handle in order to know how to decode properly... Keep dynamic...
}
