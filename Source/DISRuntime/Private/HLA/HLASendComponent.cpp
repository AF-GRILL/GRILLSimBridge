// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLASendComponent.h"
#include "DISRuntime.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFomManager.h"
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

// Called when the game starts
void UHLASendComponent::BeginPlay()
{
	Super::BeginPlay();

	RtiSubsystem = UGameplayStatics::GetGameInstance(GetWorld())->GetSubsystem<UHLARTISubsystem>();
	FederateSubsystem = GetWorld()->GetSubsystem<UHLAFederateSubsystem>();
	FederateSubsystem->OnFederateReadyChanged.AddDynamic(this, &UHLASendComponent::HandleFederateReadyChanged);

	FomManager = &FDISRuntimeModule::Get().GetFomManager();

	if (FederateSubsystem->IsFederateReady())
	{
		HandleFederateReadyChanged(true);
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
		if (HlaObjectInstanceHandle.IsValid() && HlaObjectInstanceHandle->isValid())
		{
			VariableLengthData tag;
			RtiSubsystem->DeleteObjectInstance(*HlaObjectInstanceHandle, tag);

			if (FederateSubsystem)
			{
				FederateSubsystem->RemoveObjectInstance(*HlaObjectInstanceHandle);
			}
		}
	}

	if (FederateSubsystem)
	{
		FederateSubsystem->OnFederateReadyChanged.RemoveDynamic(this, &UHLASendComponent::HandleFederateReadyChanged);
	}

	if (HlaObjectData)
	{
		HlaObjectData->OnProvideAttributeValueUpdate.RemoveAll(this);
	}
}

void UHLASendComponent::HandleFederateReadyChanged(bool FederateReady)
{
	if (FederateReady)
	{
		if (HlaObjectInstanceHandle.IsValid() && HlaObjectInstanceHandle->isValid())
		{
			return;
		}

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

			if (const auto* attributeData = FomManager->GetRegistry().FindObjectAttribute(ObjectClassName, attributeName))
			{
				AttributeNameToDataMap.Add(attributeName, *attributeData);
			}
			else
			{
				UE_LOG(LogHLASendComponent, Error, TEXT("Failed to find data in the registry pertaining to attribute %s. Skipping..."), *attributeName);
				continue;
			}

			AttributeNameToHandleMap.Add(attributeName, newAttributeHandle);
			attributeHandlesSet.insert(newAttributeHandle);
		}

		if (attributeHandlesSet.empty())
		{
			AttributeNameToDataMap.Empty();
			AttributeNameToHandleMap.Empty();
			UE_LOG(LogHLASendComponent, Error, TEXT("No valid attributes to publish for %s. HLA Send Component not initialized."), *ObjectClassName);
			return;
		}

		RtiSubsystem->PublishObjectClassAttributes(objectHandle, attributeHandlesSet);

		HlaObjectInstanceHandle = MakeUnique<ObjectInstanceHandle>(RtiSubsystem->RegisterObjectInstance(objectHandle));
		if (HlaObjectInstanceHandle.IsValid() && HlaObjectInstanceHandle->isValid())
		{
			//Register the sender as a Federate object
			HlaObjectData = FederateSubsystem->CreateObjectData(*HlaObjectInstanceHandle, objectHandle, RtiSubsystem->GetObjectInstanceName(*HlaObjectInstanceHandle));
			if (HlaObjectData)
			{
				HlaObjectData->OnProvideAttributeValueUpdate.AddUObject(this, &UHLASendComponent::ProvideAttributeValueUpdates);
			}
			else
			{
				UE_LOG(LogHLASendComponent, Warning, TEXT("No generated data class for %s. Attribute value update requests from the RTI won't be answered."), *ObjectClassName);
			}
		}
		else
		{
			UE_LOG(LogHLASendComponent, Error, TEXT("Failed to register an object instance for %s."), *ObjectClassName);
			HlaObjectInstanceHandle = nullptr;
			return;
		}

		OnFederationJoined.Broadcast();
	}
	else
	{
		if (HlaObjectData)
		{
			HlaObjectData->OnProvideAttributeValueUpdate.RemoveAll(this);
		}

		HlaObjectInstanceHandle = nullptr;
		HlaObjectData = nullptr;
		AttributeNameToDataMap.Empty();
		AttributeNameToHandleMap.Empty();
		MostRecentAttributeValues.Empty();
	}
}

//TODO: Allow interactions and directed interactions to be published/sent. Maybe from the RTI Subsystem?
//TODO: Allow objects that are just data classes and not represented by an actor to be published/sent
void UHLASendComponent::UpdateAttributeValues(TArray<FAttributeData> AttributesToUpdate)
{
	AttributeHandleValueMap attributeValuesToSend;

	for (auto& attribute : AttributesToUpdate)
	{
		//Make sure this is an attribute that the component was configured to emit
		if (const auto* handle = AttributeNameToHandleMap.Find(attribute.AttributeName))
		{
			if (!attribute.AttributeData)
			{
				UE_LOG(LogHLASendComponent, Error, TEXT("Attribute %s was assigned a null UHLAValue object. Please assign one. Attribute skipped and not updated."), *attribute.AttributeName);
				continue;
			}

			if (const auto* attributeData = AttributeNameToDataMap.Find(attribute.AttributeName))
			{
				//Convert to VariableLengthData and add to emissions
				VariableLengthData newData = HLATypeEncoder::FindAndEncodeDataType(FomManager->GetRegistry(), attributeData->DataType, *attribute.AttributeData);
				if (newData.size() != 0)
				{
					attributeValuesToSend[*handle] = newData;
					MostRecentAttributeValues.Add(*handle, newData);

					if (HlaObjectData)
					{
						HlaObjectData->SetAttribute(attribute.AttributeName, attributeData->DataType, attribute.AttributeData);
					}
				}
				else
				{
					UE_LOG(LogHLASendComponent, Error, TEXT("Attribute encoding for %s resulted in an empty VariableLengthData. Skipping sending it..."), *attribute.AttributeName);
				}
			}
			else
			{
				UE_LOG(LogHLASendComponent, Error, TEXT("No data exists in attribute map for attribute %s. Skipping sending it..."), *attribute.AttributeName);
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
		if (!attributeValuesToSend.empty())
		{
			RtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);

			if (HlaObjectData)
			{
				HlaObjectData->FinishUpdate();
			}
		}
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

	if (HlaObjectInstanceHandle.IsValid() && HlaObjectInstanceHandle->isValid())
	{
		if (!attributeValuesToSend.empty())
		{
			VariableLengthData userTag;
			RtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
		}
	}
	else
	{
		UE_LOG(LogHLASendComponent, Error, TEXT("HLA Object Class Instance Handle is not valid on the HLASendComponent. Cannot provide attribute value updates."));
	}
}
