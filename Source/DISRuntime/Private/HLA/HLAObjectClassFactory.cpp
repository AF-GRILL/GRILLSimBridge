// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAObjectClassFactory.h"
#include "HLA/HLAObjectClassData.h"
#include "DISRuntime.h"

DEFINE_LOG_CATEGORY(LogHLAObjectClassFactory);

UHLAObjectClassFactory& UHLAObjectClassFactory::Get()
{
	return FDISRuntimeModule::Get().GetObjectClassFactory();
}

void UHLAObjectClassFactory::RegisterClass(const FString& FOMClassName, TSubclassOf<UHLAObjectClassData> Class)
{
	if (!Class)
	{
		UE_LOG(LogHLAObjectClassFactory, Warning, TEXT("Null class for FOM class '%s'"), *FOMClassName);
		return;
	}

	ClassRegistry.Add(FOMClassName, Class);
}

void UHLAObjectClassFactory::FlushPendingRegistrations()
{
	for (auto& Pair : GetPendingRegistrations())
	{
		UClass* Class = Pair.Value();   // safe now: UObject system is initialized

		// Runtime backstop, in case anything bypassed the template
		if (Class && Class->IsChildOf(UHLAObjectClassData::StaticClass()))
		{
			RegisterClass(Pair.Key, Class);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("'%s' is not a UHLAObjectClassData"), *Pair.Key);
		}
	}

	GetPendingRegistrations().Empty();
}
