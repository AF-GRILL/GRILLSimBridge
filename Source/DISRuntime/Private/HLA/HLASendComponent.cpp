// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLASendComponent.h"
#include "DISRuntime.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLABridge.h"
#include "HLA/HLATypeEncoder.h"

#include "Kismet/GameplayStatics.h"
#include "StructUtils/InstancedStruct.h"

#include <RTI/Typedefs.h>

DEFINE_LOG_CATEGORY(LogHLASendComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLASendComponent::UHLASendComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHLASendComponent::UpdateAttributeValues(TArray<FAttributeData> AttributesToUpdate)
{
	AttributeHandleValueMap attributeValuesToSend;
	const HLATypeRegistry& registry = FDISRuntimeModule::Get().GetFomManager().GetRegistry();

	for (auto& attribute : AttributesToUpdate)
	{
		//Make sure this is an attribute that the component was configured to emit
		if (const auto& handle = AttributeNameToHandleMap.Find(attribute.AttributeName); handle != nullptr)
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
	if (HlaObjectInstanceHandle.IsValid() && HlaObjectInstanceHandle->isValid())
	{
		RtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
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

	VariableLengthData userTag;
	if (HlaObjectInstanceHandle.IsValid() && HlaObjectInstanceHandle->isValid())
	{
		RtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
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
	if (HlaObjectInstanceHandle.IsValid() && HlaObjectInstanceHandle->isValid())
	{
		VariableLengthData tag;
		RtiSubsystem->DeleteObjectInstance(*HlaObjectInstanceHandle, tag);
	}

	Super::EndPlay(EndPlayReason);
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

		HlaObjectInstanceHandle = MakeUnique<ObjectInstanceHandle>(RtiSubsystem->RegisterObjectInstance(objectHandle));

		//Register the sender as a Federate object
		GetWorld()->GetSubsystem<UHLAFederateSubsystem>()->ObjectInstanceActorMap.Add(*HlaObjectInstanceHandle, GetOwner());

		OnFederationJoined.Broadcast();
	}
	else
	{
		HlaObjectInstanceHandle = MakeUnique<ObjectInstanceHandle>();
	}
}
