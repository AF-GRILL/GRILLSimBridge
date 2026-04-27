// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLASendComponent.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFederateSubsystem.h"

#include "Kismet/GameplayStatics.h"

#include <RTI/Typedefs.h>

DEFINE_LOG_CATEGORY(LogHLASendComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLASendComponent::UHLASendComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHLASendComponent::ProvideAttributeValueUpdates(const AttributeHandleSet& Attributes)
{
	for (AttributeHandle attribute : Attributes)
	{
		//TODO: Get most recent values of published attributes
	}
}


// Called when the game starts
void UHLASendComponent::BeginPlay()
{
	Super::BeginPlay();

	RtiSubsystem = UGameplayStatics::GetGameInstance(GetWorld())->GetSubsystem<UHLARTISubsystem>();
	RtiSubsystem->OnFederationExecutionUpdated.AddDynamic(this, &UHLASendComponent::HandleFederationExecutionUpdated);

	if (RtiSubsystem->JoinedExecution)
	{
		HandleFederationExecutionUpdated(true);
	}
}

void UHLASendComponent::HandleFederationExecutionUpdated(bool InFederationExecution)
{
	if (InFederationExecution && !Initialized)
	{
		try
		{
			ObjectClassHandle objectHandle = RtiSubsystem->GetObjectClassHandle(ObjectClassName);
			if (objectHandle == ObjectClassHandle())
			{
				UE_LOG(LogHLASendComponent, Error, TEXT("HLA Object Class Handle was not found. HLA Send Component not initialized."));
				return;
			}

			AttributeHandleSet attributeHandlesSet = AttributeHandleSet();
			for (const FString& attributeName : AttributesToPublish)
			{
				//TODO: Think about storing the attribute handles for latest publishing data. Would help with ProvideAttributeUpdates
				//TODO: Think about storing the most recent value for each handle. Type T? HLADecodedValue?
				try
				{
					AttributeHandle newAttributeHandle = RtiSubsystem->GetAttributeHandle(objectHandle, attributeName);
					attributeHandlesSet.insert(newAttributeHandle);
				}
				//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
				catch ([[maybe_unused]] const Exception& ex)
				{
					//UE_LOG(LogFederateSubsystem, Error, TEXT("HLA Object Attribute %s for object %s was not initialize for publishing: %s"), *attributeName, *ObjectClassName, *FString(ex.what().c_str()));
					UE_LOG(LogHLASendComponent, Error, TEXT("HLA Object Attribute %s for object %s was not initialize for publishing."), *attributeName, *ObjectClassName);
				}
			}

			RtiSubsystem->PublishObjectClassAttributes(objectHandle, attributeHandlesSet);
			HlaObjectInstanceHandle = new ObjectInstanceHandle(RtiSubsystem->RegisterObjectInstance(objectHandle));
			Initialized = true;

			//Register the sender as a Federate object
			GetWorld()->GetSubsystem<UHLAFederateSubsystem>()->ObjectInstanceActorMap.Add(*HlaObjectInstanceHandle, GetOwner());
		}
		//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
		catch ([[maybe_unused]] const Exception& ex)
		{
			//UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component initialization failed due to: %s!"), *FString(ex.what().c_str()));
			UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component initialization failed."));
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
	try
	{
		if (HlaObjectInstanceHandle)
		{
			VariableLengthData tag;
			RtiSubsystem->DeleteObjectInstance(*HlaObjectInstanceHandle, tag);
			Initialized = false;
		}
	}
	//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
	catch ([[maybe_unused]] const Exception& ex)
	{
		//UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component delete object instance failed due to: %s!"), *FString(ex.what().c_str()));
		UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component delete object instance failed."));
	}

	Super::EndPlay(EndPlayReason);
}

