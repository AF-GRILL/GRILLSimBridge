// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAObjectClassFactory.h"
#include "DISRuntime.h"

UHLAObjectClassFactory& UHLAObjectClassFactory::Get()
{
	return FDISRuntimeModule::Get().GetObjectClassFactory();
}

void UHLAObjectClassFactory::RegisterClass(const FString& FOMClassName, UClass* (*GetClass)())
{
	ClassRegistry.Add(FOMClassName, GetClass());
}

void UHLAObjectClassFactory::EnqueueRegistration(const FString& FOMClassName, UClass* (*GetClass)())
{
	GetPendingRegistrations().Add({ FOMClassName, GetClass });
}

void UHLAObjectClassFactory::FlushPendingRegistrations()
{
	for (auto& Pair : GetPendingRegistrations())
	{
		RegisterClass(Pair.Key, Pair.Value);
	}

	GetPendingRegistrations().Empty();
}
