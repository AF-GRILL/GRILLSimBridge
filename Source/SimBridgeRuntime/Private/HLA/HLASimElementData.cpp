// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLASimElementData.h"

//Project headers
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAStructFactory.h"

//Unreal Engine headers
#include "Delegates/IDelegateInstance.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY(LogHLAData);

using namespace rti1516_2025;

namespace
{
	//Static, per concrete class. TUniquePtr keeps entries stable if the outer map rehashes.
	using FPropertyMap = TMap<FString, FProperty*>;
	using FPropertyCache = TMap<const UClass*, TUniquePtr<FPropertyMap>>;

	FPropertyCache& GetPropertyCache()
	{
		static FPropertyCache Cache;

#if WITH_EDITOR
		//Wipes every entry after a hot reload or Live Coding patch. Prevents stale pointers or misses
		static const FDelegateHandle ReloadHandle = FCoreUObjectDelegates::ReloadCompleteDelegate.AddLambda(
			[](EReloadCompleteReason)
			{
				GetPropertyCache().Empty();
			});
#endif

		return Cache;
	}

	FPropertyMap& GetPropertyMap(const UClass* Class)
	{
		TUniquePtr<FPropertyMap>& entry = GetPropertyCache().FindOrAdd(Class);
		if (!entry)
		{
			entry = MakeUnique<FPropertyMap>();
		}
		return *entry;
	}
}

void UHLASimElementData::GetPropertyAndPropertyMemory(const FString& PropertyName, FProperty*& Property, void*& PropertyMemory)
{
	Property = nullptr;
	PropertyMemory = nullptr;
	FPropertyMap& properties = GetPropertyMap(GetClass());

	//Quick lookup if this property has been cached before
	if (FProperty** cachedProp = properties.Find(PropertyName))
	{
		Property = *cachedProp;
	}
	else
	{
		//If not cached, use Unreal Engine's reflection system to locate a property of this class with the given name
		Property = GetClass()->FindPropertyByName(FName(*PropertyName));
		properties.Add(PropertyName, Property);

		if (!Property)
		{
			//Log a miss. Only printed once per property miss.
			UE_LOG(LogHLAData, Warning, TEXT("Property %s not found on class %s"), *PropertyName, *GetClass()->GetName());
		}
	}

	if (!Property)
	{
		return;
	}

	//Get the property's memory
	PropertyMemory = Property->ContainerPtrToValuePtr<void>(this);
}

void UHLASimElementData::PostDecode(const TArray<FHLAPropertyData>& DataToDecode)
{
	//Iterate over all of the data given
	for (const auto& data : DataToDecode)
	{
		if (!data.Data)
		{
			continue;
		}

		FProperty* property = nullptr;
		void* targetMemory = nullptr;
		GetPropertyAndPropertyMemory(data.Name, property, targetMemory);
		if (!property || !targetMemory)
		{
			return;
		}

		//Safely assign the incoming UHLAValue data into the native property memory
		AssignValueToProperty(property, targetMemory, data.Data);

		OnPropertyDecoded(data);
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
		uint64 val = HLAValue->AsUInt64();
		enumProp->GetUnderlyingProperty()->SetIntPropertyValue(TargetMemory, val);
	}
	else if (FStructProperty* structProp = CastField<FStructProperty>(Property))
	{
		const UHLAStructFactory& structFactory = UHLAStructFactory::Get();

		//This class should always be used for generated HLA FOM types. Locate struct in the struct factory and use its AssignFromValue function
		const auto& structInfo = structFactory.GetStructScriptRegistry().Find(structProp->Struct);
		if (structInfo && structInfo->AssignFromValue)
		{
			structInfo->AssignFromValue(TargetMemory, HLAValue);
		}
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

UHLAValue* UHLASimElementData::GetValueFromPropertyName(const FString& PropertyName)
{
	FProperty* property = nullptr;
	void* targetMemory = nullptr;
	GetPropertyAndPropertyMemory(PropertyName, property, targetMemory);

	if (!property || !targetMemory)
	{
		return nullptr;
	}

	return AssignPropertyToValue(property, targetMemory);
}

UHLAValue* UHLASimElementData::AssignPropertyToValue(FProperty* Property, void* PropertyMemory)
{
	if (!Property || !PropertyMemory)
	{
		return nullptr;
	}

	UHLAValue* newPropertyValue = NewObject<UHLAValue>();
	//Use proper getter from UHLAValue based on the data the property is expecting
	if (FNumericProperty* numProp = CastField<FNumericProperty>(Property))
	{
		if (numProp->IsFloatingPoint())
		{
			double val = numProp->GetFloatingPointPropertyValue(PropertyMemory);
			newPropertyValue->SetFromDouble(val);
		}
		else if (CastField<FUInt64Property>(Property) || CastField<FUInt32Property>(Property)
			|| CastField<FUInt16Property>(Property) || CastField<FByteProperty>(Property))
		{
			uint64 val = numProp->GetUnsignedIntPropertyValue(PropertyMemory);
			newPropertyValue->SetFromUInt64(val);
		}
		else
		{
			int64 val = numProp->GetSignedIntPropertyValue(PropertyMemory);
			newPropertyValue->SetFromInt64(val);
		}
	}
	else if (FBoolProperty* boolProp = CastField<FBoolProperty>(Property))
	{
		bool val = boolProp->GetPropertyValue(PropertyMemory);
		newPropertyValue->SetFromBool(val);
	}
	else if (FStrProperty* strProp = CastField<FStrProperty>(Property))
	{
		FString val = strProp->GetPropertyValue(PropertyMemory);
		newPropertyValue->SetFromString(val);
	}
	else if (FEnumProperty* enumProp = CastField<FEnumProperty>(Property))
	{
		uint64 val = enumProp->GetUnderlyingProperty()->GetUnsignedIntPropertyValue(PropertyMemory);
		newPropertyValue->SetFromUInt64(val);
	}
	else if (FStructProperty* structProp = CastField<FStructProperty>(Property))
	{
		const UHLAStructFactory& structFactory = UHLAStructFactory::Get();

		//This class should always be used for generated HLA FOM types. Locate struct in the struct factory and use its AssignFromValue function
		const auto& structInfo = structFactory.GetStructScriptRegistry().Find(structProp->Struct);
		if (structInfo && structInfo->AssignFromValue)
		{
			newPropertyValue = structInfo->ToHLAValue(PropertyMemory);
		}
	}
	else if (FArrayProperty* arrayProp = CastField<FArrayProperty>(Property))
	{
		FScriptArrayHelper arrayHelper(arrayProp, PropertyMemory);

		for (int32 i = 0; i < arrayHelper.Num(); ++i)
		{
			uint8* ElementPtr = arrayHelper.GetElementPtr(i);
			UHLAValue* arrayProperty = AssignPropertyToValue(arrayProp->Inner, ElementPtr);
			newPropertyValue->ArrayElements.Add(arrayProperty);
		}
	}

	return newPropertyValue;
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
