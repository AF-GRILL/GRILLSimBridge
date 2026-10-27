// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAInteractionFactory.h"
#include "HLA/HLAInteractionClassData.h"
#include "DISRuntime.h"

DEFINE_LOG_CATEGORY(LogHLAInteractionClassFactory);

UHLAInteractionFactory& UHLAInteractionFactory::Get()
{
	return FDISRuntimeModule::Get().GetInteractionFactory();
}

void UHLAInteractionFactory::RegisterClass(const FString& FOMInteractionName, TSubclassOf<UHLAInteractionClassData> Class)
{
	if (!Class)
	{
		UE_LOG(LogHLAInteractionClassFactory, Warning, TEXT("Null class for FOM class '%s'"), *FOMInteractionName);
		return;
	}

	InteractionRegistry.Add(FOMInteractionName, Class);
}

void UHLAInteractionFactory::FlushPendingRegistrations()
{
	for (auto& Pair : GetPendingRegistrations())
	{
		UClass* Class = Pair.Value();   // safe now: UObject system is initialized

		// Runtime backstop, in case anything bypassed the template
		if (Class && Class->IsChildOf(UHLAInteractionClassData::StaticClass()))
		{
			RegisterClass(Pair.Key, Class);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("'%s' is not a UHLAInteractionClassData"), *Pair.Key);
		}
	}

	GetPendingRegistrations().Empty();
}
