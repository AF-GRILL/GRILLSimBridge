// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAObjectFactory.h"

//Project headers
#include "SimBridgeRuntime.h"
#include "HLA/HLAObjectData.h"

DEFINE_LOG_CATEGORY(LogHLAObjectFactory);

UHLAObjectFactory& UHLAObjectFactory::Get()
{
	return FSimBridgeRuntimeModule::Get().GetObjectClassFactory();
}

void UHLAObjectFactory::RegisterClass(const FString& FOMClassName, TSubclassOf<UHLAObjectData> Class)
{
	if (!Class)
	{
		UE_LOG(LogHLAObjectFactory, Warning, TEXT("Null class for FOM class '%s'"), *FOMClassName);
		return;
	}

	ClassRegistry.Add(FOMClassName, Class);
}

void UHLAObjectFactory::FlushPendingRegistrations()
{
	for (auto& Pair : GetPendingRegistrations())
	{
		UClass* Class = Pair.Value();

		// Runtime backstop, in case anything bypassed the template
		if (Class && Class->IsChildOf(UHLAObjectData::StaticClass()))
		{
			RegisterClass(Pair.Key, Class);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("'%s' is not a UHLAObjectData"), *Pair.Key);
		}
	}

	GetPendingRegistrations().Empty();
}
