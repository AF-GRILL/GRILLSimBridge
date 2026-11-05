// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLASimElementData.h"

//Project headers
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAStructFactory.h"

//Unreal Engine headers
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY(LogHLAData);

using namespace rti1516_2025;

void UHLASimElementData::PostDecode(const TArray<FHLAPropertyDataWithDataType>& DataToDecode)
{
	//Iterate over all of the data given
	for (FHLAPropertyDataWithDataType data : DataToDecode)
	{
		if (!data.Data)
		{
			continue;
		}

		//Quick lookup if this property has been cached before
		FProperty* property = nullptr;
		if (FProperty** cachedProp = PropertyCache.Find(data.Name))
		{
			property = *cachedProp;
		}
		else
		{
			//If not cached, use Unreal Engine's reflection system to locate a property of this class with the given name
			property = GetClass()->FindPropertyByName(FName(*data.Name));
			if (property)
			{
				PropertyCache.Add(data.Name, property);
			}
		}

		if (!property)
		{
			UE_LOG(LogHLAData, Warning, TEXT("Property %s not found on class %s"), *data.Name, *GetClass()->GetName());
			continue;
		}

		//Get the property's memory
		void* targetMemory = property->ContainerPtrToValuePtr<void>(this);
		if (!targetMemory)
		{
			continue;
		}

		// Safely assign the incoming UHLAValue data into the native property memory
		AssignValueToProperty(property, targetMemory, data.Data);
		OnPropertyUpdated.Broadcast(data);
	}
}

void UHLASimElementData::AssignValueToProperty(FProperty* Property, void* TargetMemory, UHLAValue* HLAValue)
{
	if (!Property || !TargetMemory || !HLAValue)
	{
		return;
	}
	//Use proper getter from UHLAValue based on the data the property is expecting
	if (FNumericProperty* numProp = CastField<FNumericProperty>(Property))
	{
		if (numProp->IsFloatingPoint())
		{
			double val = HLAValue->AsDouble();
			numProp->SetFloatingPointPropertyValue(TargetMemory, val);
		}
		else if (CastField<FUInt64Property>(Property) || CastField<FUInt32Property>(Property)
			|| CastField<FUInt16Property>(Property) || CastField<FByteProperty>(Property))
		{
			uint64 val = HLAValue->AsUInt64();
			numProp->SetIntPropertyValue(TargetMemory, val);
		}
		else
		{
			int64 val = HLAValue->AsInt64();
			numProp->SetIntPropertyValue(TargetMemory, val);
		}
	}
	else if (FBoolProperty* boolProp = CastField<FBoolProperty>(Property))
	{
		boolProp->SetPropertyValue(TargetMemory, HLAValue->AsBool());
	}
	else if (FStrProperty* strProp = CastField<FStrProperty>(Property))
	{
		strProp->SetPropertyValue(TargetMemory, HLAValue->AsString());
	}
	else if (FEnumProperty* enumProp = CastField<FEnumProperty>(Property))
	{
		uint64 Val = HLAValue->AsUInt64();
		enumProp->GetUnderlyingProperty()->SetIntPropertyValue(TargetMemory, Val);
	}
	else if (FStructProperty* structProp = CastField<FStructProperty>(Property))
	{
#if WITH_METADATA
		FString hlaDataType = structProp->GetMetaData(TEXT("HLADataType"));
		
		//This class should always be used for generated HLA FOM types. Locate struct in the struct factory and use its AssignFromValue function
		const FHLAStructTypeInfo* structFactoryInfo = UHLAStructFactory::Get().GetStructNameRegistry().Find(hlaDataType);
		if (structFactoryInfo && structFactoryInfo->AssignFromValue)
		{
			structFactoryInfo->AssignFromValue(TargetMemory, HLAValue);
		}
#endif
	}
	else if (FArrayProperty* arrayProp = CastField<FArrayProperty>(Property))
	{
		FScriptArrayHelper arrayHelper(arrayProp, TargetMemory);
		const TArray<TObjectPtr<UHLAValue>>& incomingElements = HLAValue->ArrayElements;

		//Resize target array to match incoming data count safely
		arrayHelper.Resize(incomingElements.Num());

		for (int32 i = 0; i < incomingElements.Num(); ++i)
		{
			if (incomingElements[i])
			{
				uint8* ElementPtr = arrayHelper.GetElementPtr(i);
				AssignValueToProperty(arrayProp->Inner, ElementPtr, incomingElements[i]);
			}
		}
	}
}

UHLARTISubsystem* UHLASimElementData::GetRtiSubsystem()
{
	if (!RtiSubsystem.IsValid())
	{
		if (UWorld* world = GetWorld())
		{
			if (UGameInstance* gameInstance = world->GetGameInstance())
			{
				RtiSubsystem = gameInstance->GetSubsystem<UHLARTISubsystem>();
			}
		}
	}
	return RtiSubsystem.Get();
}
