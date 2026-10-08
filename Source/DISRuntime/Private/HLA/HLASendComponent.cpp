// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLASendComponent.h"
#include "DISRuntime.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAObjectClassData.h"
#include "HLA/HLATypeEncoder.h"

#include "Kismet/GameplayStatics.h"

#include <RTI/Typedefs.h>

DEFINE_LOG_CATEGORY(LogHLASendComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLASendComponent::UHLASendComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}
//TODO: Allow interactions and directed interactions to be published/sent
//TODO: Allow objects that are just data classes and not represented by an actor to be published/sent
void UHLASendComponent::UpdateAttributeValues(TArray<FAttributeData> AttributesToUpdate)
{
	AttributeHandleValueMap attributeValuesToSend;
	const HLATypeRegistry& registry = FDISRuntimeModule::Get().GetFomManager().GetRegistry();

	for (auto& attribute : AttributesToUpdate)
	{
		//Make sure this is an attribute that the component was configured to emit
		if (const auto* handle = AttributeNameToHandleMap.Find(attribute.AttributeName))
		{
			//Convert to VariableLengthData and add to emissions
			VariableLengthData newData = HLATypeEncoder::FindAndEncodeDataType(registry, attribute.AttributeDataType, *attribute.AttributeData);
			if (newData.size() != 0)
			{
				attributeValuesToSend[*handle] = newData;
				MostRecentAttributeValues.Add(*handle, newData);
			}
			else
			{
				UE_LOG(LogHLASendComponent, Error, TEXT("Attribute encoding for %s resulted in an empty VariableLengthData. Skipping sending it..."), *attribute.AttributeName);
			}
		}
		else
		{
			UE_LOG(LogHLASendComponent, Error, TEXT("Attribute %s was not found in the list of attributes that should be handled. Skipping..."), *attribute.AttributeName);
		}
	}

	VariableLengthData userTag;
	if (HlaObjectData && HlaObjectData->HlaObjectInstanceHandle.IsValid() && HlaObjectData->HlaObjectInstanceHandle->isValid())
	{
		RtiSubsystem->UpdateAttributeValues(*HlaObjectData->HlaObjectInstanceHandle, attributeValuesToSend, userTag);
	}
	else
	{
		UE_LOG(LogHLASendComponent, Error, TEXT("HLA Object Class Instance Handle is not valid on the HLASendComponent. Cannot update attribute values."));
	}
}

void UHLASendComponent::ProvideAttributeValueUpdates(const AttributeHandleSet& Attributes)
{
	AttributeHandleValueMap attributeValuesToSend;
	for (AttributeHandle attribute : Attributes)
	{
		if (const VariableLengthData* handleData = MostRecentAttributeValues.Find(attribute))
		{
			attributeValuesToSend[attribute] = *handleData;
		}
	}
	
	if (HlaObjectData && HlaObjectData->HlaObjectInstanceHandle.IsValid() && HlaObjectData->HlaObjectInstanceHandle->isValid())
	{
		VariableLengthData userTag;
		RtiSubsystem->UpdateAttributeValues(*HlaObjectData->HlaObjectInstanceHandle, attributeValuesToSend, userTag);
	}
	else
	{
		UE_LOG(LogHLASendComponent, Error, TEXT("HLA Object Class Instance Handle is not valid on the HLASendComponent. Cannot provide attribute value updates."));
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
		HandleFederationExecutionUpdated(true, FString());
	}
}

// Called every frame
void UHLASendComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UHLASendComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (RtiSubsystem)
	{
		RtiSubsystem->OnFederationExecutionUpdated.RemoveDynamic(this, &UHLASendComponent::HandleFederationExecutionUpdated);

		if (HlaObjectData && HlaObjectData->HlaObjectInstanceHandle.IsValid() && HlaObjectData->HlaObjectInstanceHandle->isValid())
		{
			VariableLengthData tag;
			RtiSubsystem->DeleteObjectInstance(*HlaObjectData->HlaObjectInstanceHandle, tag);
		}
	}

	if (HlaObjectData)
	{
		HlaObjectData->OnProvideAttributeValueUpdate.RemoveAll(this);
	}
}

void UHLASendComponent::HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed)
{
	if (InFederationExecution)
	{
		ObjectClassHandle objectHandle = RtiSubsystem->GetObjectClassHandle(ObjectClassName);
		if (!objectHandle.isValid())
		{
			UE_LOG(LogHLASendComponent, Error, TEXT("HLA Object Class Handle was not found. HLA Send Component not initialized."));
			return;
		}

		AttributeHandleSet attributeHandlesSet = AttributeHandleSet();
		for (const FString& attributeName : AttributesToPublish)
		{
			AttributeHandle newAttributeHandle = RtiSubsystem->GetAttributeHandle(objectHandle, attributeName);

			if (!newAttributeHandle.isValid())
			{
				UE_LOG(LogHLASendComponent, Error, TEXT("HLA Attribute Handle was not found for %s. Skipping..."), *attributeName);
				continue;
			}

			AttributeNameToHandleMap.Add(attributeName, newAttributeHandle);
			attributeHandlesSet.insert(newAttributeHandle);
		}

		RtiSubsystem->PublishObjectClassAttributes(objectHandle, attributeHandlesSet);

		ObjectInstanceHandle instanceHandle = RtiSubsystem->RegisterObjectInstance(objectHandle);

		//Register the sender as a Federate object
		HlaObjectData = GetWorld()->GetSubsystem<UHLAFederateSubsystem>()->CreateObjectData(instanceHandle, objectHandle, RtiSubsystem->GetObjectInstanceName(instanceHandle));

		if (HlaObjectData)
		{
			HlaObjectData->OnProvideAttributeValueUpdate.AddUObject(this, &UHLASendComponent::ProvideAttributeValueUpdates);
		}

		OnFederationJoined.Broadcast();
	}
	else
	{
		HlaObjectData = nullptr;
	}
}
