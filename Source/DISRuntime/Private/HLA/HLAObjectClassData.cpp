// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAObjectClassData.h"
#include "DISRuntime.h"
#include "HLA/HLATypeEncoder.h"
#include "HLA/HLARTISubsystem.h"

DEFINE_LOG_CATEGORY(LogHLAObjectClassData);

using namespace rti1516_2025;

void UHLAObjectClassData::SetSingleAttribute(const FHLAPropertyData& AttributeToSet)
{
	if (const auto* attributeData = AttributeNameToDataMap.Find(AttributeToSet.Name))
	{
		Attributes.Add(AttributeToSet.Name, AttributeToSet.Data);
		OnAttributeUpdated.Broadcast(AttributeToSet.Name, attributeData->DataType, AttributeToSet.Data);

		PostDecode();
		OnObjectUpdated.Broadcast();
	}
	else
	{
		UE_LOG(LogHLAObjectClassData, Error, TEXT("No data exists in attribute map for attribute %s. Skipping setting it..."), *AttributeToSet.Name);
	}
}

void UHLAObjectClassData::SetAttributes(const TArray<FHLAPropertyData>& AttributesToSet)
{
	for (const FHLAPropertyData& attribute : AttributesToSet)
	{
		if (const auto* attributeData = AttributeNameToDataMap.Find(attribute.Name))
		{
			Attributes.Add(attribute.Name, attribute.Data);
			OnAttributeUpdated.Broadcast(attribute.Name, attributeData->DataType, attribute.Data);
		}
		else
		{
			UE_LOG(LogHLAObjectClassData, Error, TEXT("No data exists in attribute map for attribute %s. Skipping setting it..."), *attribute.Name);
		}
	}

	PostDecode();
	OnObjectUpdated.Broadcast();
}

void UHLAObjectClassData::ProvideAttributeValueUpdates(const AttributeHandleSet& AttributesToUpdate)
{
	AttributeHandleValueMap attributeValuesToSend;
	for (AttributeHandle attribute : AttributesToUpdate)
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
			if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
			{
				VariableLengthData userTag;
				rtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
			}
		}
	}
	else
	{
		UE_LOG(LogHLAObjectClassData, Error, TEXT("HLA Object Class Instance Handle is not valid on HLA Object Data for FOM class %s. Cannot provide attribute value updates."), *FomClassName);
	}
}

void UHLAObjectClassData::UpdateAttributeValues(const TArray<FHLAPropertyData>& AttributesToUpdate)
{
	if (!LocallyOwned)
	{
		UE_LOG(LogHLAObjectClassData, Error, TEXT("HLA Object Data for FOM class %s is not owned, so cannot update attributes of it."), *FomClassName);
		return;
	}

	if (!HlaObjectInstanceHandle.IsValid() || !HlaObjectInstanceHandle->isValid())
	{
		UE_LOG(LogHLAObjectClassData, Error, TEXT("HLA Object Class Instance Handle is not valid on HLA Object Data for FOM class %s. Cannot provide attribute value updates."), *FomClassName);
		return;
	}

	const HLATypeRegistry& registry = FDISRuntimeModule::Get().GetFomManager().GetRegistry();

	AttributeHandleValueMap attributeValuesToSend;
	TArray<FHLAPropertyData> updatedAttributes;
	for (auto& attribute : AttributesToUpdate)
	{
		//Make sure this is an attribute that the component was configured to emit
		if (const auto* handle = AttributeNameToHandleMap.Find(attribute.Name))
		{
			if (!attribute.Data)
			{
				UE_LOG(LogHLAObjectClassData, Error, TEXT("Attribute %s was assigned a null UHLAValue object. Please assign one. Attribute skipped and not updated."), *attribute.Name);
				continue;
			}

			if (const auto* attributeData = AttributeNameToDataMap.Find(attribute.Name))
			{
				//Convert to VariableLengthData and add to emissions
				VariableLengthData newData = HLATypeEncoder::FindAndEncodeDataType(registry, attributeData->DataType, *attribute.Data);
				if (newData.size() != 0)
				{
					attributeValuesToSend[*handle] = newData;
					MostRecentAttributeValues.Add(*handle, newData);
					updatedAttributes.Add(attribute);
				}
				else
				{
					UE_LOG(LogHLAObjectClassData, Error, TEXT("Attribute encoding for %s resulted in an empty VariableLengthData. Skipping..."), *attribute.Name);
				}
			}
			else
			{
				UE_LOG(LogHLAObjectClassData, Error, TEXT("No data exists in attribute map for attribute %s. Skipping..."), *attribute.Name);
			}
		}
		else
		{
			UE_LOG(LogHLAObjectClassData, Error, TEXT("Attribute %s was not found in the list of attributes that should be handled. Skipping..."), *attribute.Name);
		}
	}

	if (!attributeValuesToSend.empty())
	{
		SetAttributes(updatedAttributes);

		if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
		{
			VariableLengthData userTag;
			rtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
		}
	}
}

UHLARTISubsystem* UHLAObjectClassData::GetRtiSubsystem()
{
	if (!RtiSubsystem.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			if (UGameInstance* GameInstance = World->GetGameInstance())
			{
				RtiSubsystem = GameInstance->GetSubsystem<UHLARTISubsystem>();
			}
		}
	}
	return RtiSubsystem.Get();
}
