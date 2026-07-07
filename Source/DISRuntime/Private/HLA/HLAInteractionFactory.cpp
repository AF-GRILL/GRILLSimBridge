// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAInteractionFactory.h"
#include "DISRuntime.h"
#include "HLA/HLAInteractionData.h"

UHLAInteractionFactory& UHLAInteractionFactory::Get()
{
    return FDISRuntimeModule::Get().GetInteractionFactory();
}

void UHLAInteractionFactory::RegisterClass(const FString& FOMInteractionName, UClass* Class)
{
    InteractionRegistry.Add(FOMInteractionName, Class);
}

void UHLAInteractionFactory::EnqueueRegistration(const FString& FOMInteractionName, UClass* Class)
{
    GetPendingRegistrations().Add({ FOMInteractionName, Class });
}

void UHLAInteractionFactory::FlushPendingRegistrations()
{
    for (auto& Pair : GetPendingRegistrations())
    {
        InteractionRegistry.Add(Pair.Key, Pair.Value);
    }

    GetPendingRegistrations().Empty();
}
