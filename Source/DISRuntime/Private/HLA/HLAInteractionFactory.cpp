// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAInteractionFactory.h"
#include "DISRuntime.h"

UHLAInteractionFactory& UHLAInteractionFactory::Get()
{
	return FDISRuntimeModule::Get().GetInteractionFactory();
}

void UHLAInteractionFactory::RegisterClass(const FString& FOMInteractionName, UClass* (*GetClass)())
{
	InteractionRegistry.Add(FOMInteractionName, GetClass());
}

void UHLAInteractionFactory::EnqueueRegistration(const FString& FOMInteractionName, UClass* (*GetClass)())
{
	GetPendingRegistrations().Add({ FOMInteractionName, GetClass });
}

void UHLAInteractionFactory::FlushPendingRegistrations()
{
	for (auto& Pair : GetPendingRegistrations())
	{
		RegisterClass(Pair.Key, Pair.Value);
	}

	GetPendingRegistrations().Empty();
}
