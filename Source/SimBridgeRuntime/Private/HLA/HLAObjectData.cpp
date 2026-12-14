// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAObjectData.h"

//Project headers
#include "SimBridgeRuntime.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLATypeEncoder.h"

//Unreal Engine headers
#include "UObject/ScriptDelegateFwd.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY(LogHLAObjectData);

using namespace rti1516_2025;

namespace
{
	//Static, per concrete class, keyed by the attribute's name. nullptr means "no changed-delegate".
	using FDelegateMap = TMap<FString, FMulticastDelegateProperty*>;
	using FDelegateCache = TMap<const UClass*, TUniquePtr<FDelegateMap>>;

	FDelegateCache& GetDelegateCache()
	{
		static FDelegateCache Cache;

#if WITH_EDITOR
		//Wipes every entry after a hot reload or Live Coding patch. Prevents stale pointers or misses
		static const FDelegateHandle ReloadHandle = FCoreUObjectDelegates::ReloadCompleteDelegate.AddLambda(
			[](EReloadCompleteReason)
			{
				GetDelegateCache().Empty();
			});
#endif

		return Cache;
	}

	FDelegateMap& GetDelegateMap(const UClass* Class)
	{
		TUniquePtr<FDelegateMap>& entry = GetDelegateCache().FindOrAdd(Class);
		if (!entry)
		{
			entry = MakeUnique<FDelegateMap>();
		}
		return *entry;
	}
}

void UHLAObjectData::OnPropertyDecoded(const FHLAPropertyData& Decoded)
{
	if (LocallyOwned)
	{
		return;
	}

	FDelegateMap& delegates = GetDelegateMap(GetClass());

	//Quick lookup if this delegate has been cached before
	FMulticastDelegateProperty* delegateProp = nullptr;
	if (FMulticastDelegateProperty** cachedProp = delegates.Find(Decoded.Name))
	{
		delegateProp = *cachedProp;
	}
	else
	{
		//If not cached, use Unreal Engine's reflection system to locate a delegate of this class with the given name
		const FString delegateName = FString::Printf(TEXT("On%sChanged"), *Decoded.Name);
		delegateProp = CastField<FMulticastDelegateProperty>(GetClass()->FindPropertyByName(FName(delegateName)));
		delegates.Add(Decoded.Name, delegateProp);
	}

	if (delegateProp)
	{
		if (const FMulticastScriptDelegate* scriptDelegate = delegateProp->GetMulticastDelegate(delegateProp->ContainerPtrToValuePtr<void>(this)))
		{
			scriptDelegate->ProcessDelegate<UObject>(nullptr);
		}
	}
}

void UHLAObjectData::ProvideAttributeValueUpdates(const AttributeHandleSet& AttributesToUpdate)
{
	if (HlaObjectInstanceHandle.IsValid() && HlaObjectInstanceHandle->isValid())
	{
		//Iterate through all attributes being requested and return the most up to date values
		AttributeHandleValueMap attributeValuesToSend;
		for (AttributeHandle attribute : AttributesToUpdate)
		{
			if (const VariableLengthData* handleData = MostRecentAttributeValues.Find(attribute))
			{
				attributeValuesToSend[attribute] = *handleData;
			}
		}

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
		UE_LOG(LogHLAObjectData, Error, TEXT("HLA Object Class Instance Handle is not valid on HLA Object Data for FOM class %s. Cannot provide attribute value updates."), *FomClassName);
	}
}

void UHLAObjectData::UpdateAttributeValues(const TArray<FString>& AttributesToUpdate)
{
	if (!LocallyOwned)
	{
		UE_LOG(LogHLAObjectData, Error, TEXT("HLA Object Data for FOM class %s is not owned, so cannot update attributes of it."), *FomClassName);
		return;
	}

	if (!HlaObjectInstanceHandle.IsValid() || !HlaObjectInstanceHandle->isValid())
	{
		UE_LOG(LogHLAObjectData, Error, TEXT("HLA Object Class Instance Handle is not valid on HLA Object Data for FOM class %s. Cannot provide attribute value updates."), *FomClassName);
		return;
	}

	const HLATypeRegistry& registry = FSimBridgeRuntimeModule::Get().GetFomManager().GetRegistry();

	AttributeHandleValueMap attributeValuesToSend;
	for (const FString& attributeName : AttributesToUpdate)
	{
		//Make sure this is an attribute that the component was configured to emit
		if (const auto* handle = AttributeNameToHandleMap.Find(attributeName))
		{
			if (const auto* attributeData = AttributeNameToDataMap.Find(attributeName))
			{
				UHLAValue* attributeValue = GetValueFromPropertyName(attributeName);

				//Convert to VariableLengthData and add to emissions
				VariableLengthData newData = HLATypeEncoder::FindAndEncodeDataType(registry, attributeData->DataType, *attributeValue);
				if (newData.size() != 0)
				{
					attributeValuesToSend[*handle] = newData;
					MostRecentAttributeValues.Add(*handle, newData);
				}
				else
				{
					UE_LOG(LogHLAObjectData, Error, TEXT("Attribute encoding for %s resulted in an empty VariableLengthData. Skipping..."), *attributeName);
				}
			}
			else
			{
				UE_LOG(LogHLAObjectData, Error, TEXT("No data exists in attribute map for attribute %s. Skipping..."), *attributeName);
			}
		}
		else
		{
			UE_LOG(LogHLAObjectData, Error, TEXT("Attribute %s was not found in the list of attributes that should be handled. Skipping..."), *attributeName);
		}
	}

	if (!attributeValuesToSend.empty())
	{
		if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
		{
			VariableLengthData userTag;
			rtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
		}
	}
}

void UHLAObjectData::UpdateAllAttributesBeingPublished()
{
	if (!LocallyOwned)
	{
		UE_LOG(LogHLAObjectData, Error, TEXT("HLA Object Data for FOM class %s is not owned, so cannot update attributes of it."), *FomClassName);
		return;
	}

	if (!HlaObjectInstanceHandle.IsValid() || !HlaObjectInstanceHandle->isValid())
	{
		UE_LOG(LogHLAObjectData, Error, TEXT("HLA Object Class Instance Handle is not valid on HLA Object Data for FOM class %s. Cannot provide attribute value updates."), *FomClassName);
		return;
	}

	const HLATypeRegistry& registry = FSimBridgeRuntimeModule::Get().GetFomManager().GetRegistry();

	AttributeHandleValueMap attributeValuesToSend;
	for (const auto& attributeHandle : AttributeNameToHandleMap)
	{
		if (const auto* attributeData = AttributeNameToDataMap.Find(attributeHandle.Key))
		{
			UHLAValue* attributeValue = GetValueFromPropertyName(attributeHandle.Key);

			//Convert to VariableLengthData and add to emissions
			VariableLengthData newData = HLATypeEncoder::FindAndEncodeDataType(registry, attributeData->DataType, *attributeValue);
			if (newData.size() != 0)
			{
				attributeValuesToSend[attributeHandle.Value] = newData;
				MostRecentAttributeValues.Add(attributeHandle.Value, newData);
			}
			else
			{
				UE_LOG(LogHLAObjectData, Error, TEXT("Attribute encoding for %s resulted in an empty VariableLengthData. Skipping..."), *attributeHandle.Key);
			}
		}
		else
		{
			UE_LOG(LogHLAObjectData, Error, TEXT("No data exists in attribute map for attribute %s. Skipping..."), *attributeHandle.Key);
		}
	}

	if (!attributeValuesToSend.empty())
	{
		if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
		{
			VariableLengthData userTag;
			rtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
		}
	}
}

void UHLAObjectData::AddNewHandledAttribute(const rti1516_2025::AttributeHandle& Handle, const HLAObjectAttribute& Data)
{
	if (!AttributeNameToHandleMap.Contains(Data.Name))
	{
		AttributeNameToHandleMap.Add(Data.Name, Handle);
	}

	if (!AttributeNameToDataMap.Contains(Data.Name))
	{
		AttributeNameToDataMap.Add(Data.Name, Data);
	}
}
