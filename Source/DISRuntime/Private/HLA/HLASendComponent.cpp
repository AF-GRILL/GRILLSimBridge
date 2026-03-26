// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLASendComponent.h"
#include "HLA/HLARTISubsystem.h"

#include "Kismet/GameplayStatics.h"

#include <RTI/Typedefs.h>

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

	RtiSubsystem = UGameplayStatics::GetGameInstance(GetWorld())->GetSubsystem<UHLARTISubsystem>();

	try
	{
		HlaObjectInstanceHandle = new ObjectInstanceHandle(RtiSubsystem->RegisterObjectInstance(RtiObjectClassName));
		Initialized = true;
	}
	catch (const Exception& ex)
	{
		UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component initialization failed due to: %s!"), *FString(ex.what().c_str()));
	}
}


// Called every frame
void UHLASendComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UHLASendComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	try
	{
		VariableLengthData tag;
		RtiSubsystem->DeleteObjectInstance(*HlaObjectInstanceHandle, tag);
		Initialized = false;
	}
	catch (const Exception& ex)
	{
		UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component delete object instance failed due to: %s!"), *FString(ex.what().c_str()));
	}

	Super::EndPlay(EndPlayReason);
}

