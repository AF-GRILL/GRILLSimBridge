// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAObjectClassFactory.h"
#include "DISRuntime.h"
#include "HLA/HLAObjectClassData.h"

UHLAObjectClassFactory& UHLAObjectClassFactory::Get()
{
    return FDISRuntimeModule::Get().GetObjectClassFactory();
}

void UHLAObjectClassFactory::RegisterClass(const FString& FOMClassName, UClass* Class)
{
    ClassRegistry.Add(FOMClassName, Class);
}

void UHLAObjectClassFactory::EnqueueRegistration(const FString& FOMClassName, UClass* Class)
{
    GetPendingRegistrations().Add({ FOMClassName, Class });
}

void UHLAObjectClassFactory::FlushPendingRegistrations()
{
    for (auto& Pair : GetPendingRegistrations())
    {
        ClassRegistry.Add(Pair.Key, Pair.Value);
    }

    GetPendingRegistrations().Empty();
}
