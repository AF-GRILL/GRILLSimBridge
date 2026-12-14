// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAInteractionFactory.h"

//Project headers
#include "SimBridgeRuntime.h"
#include "HLA/HLAInteractionData.h"

DEFINE_LOG_CATEGORY(LogHLAInteractionClassFactory);

UHLAInteractionFactory& UHLAInteractionFactory::Get()
{
	return FSimBridgeRuntimeModule::Get().GetInteractionFactory();
}

void UHLAInteractionFactory::RegisterClass(const FString& FOMInteractionName, TSubclassOf<UHLAInteractionData> Class)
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
		UClass* Class = Pair.Value();

		// Runtime backstop, in case anything bypassed the template
		if (Class && Class->IsChildOf(UHLAInteractionData::StaticClass()))
		{
			RegisterClass(Pair.Key, Class);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("'%s' is not a UHLAInteractionData"), *Pair.Key);
		}
	}

	GetPendingRegistrations().Empty();
}
