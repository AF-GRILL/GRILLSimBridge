// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAStructFactory.h"

//Project headers
#include "SimBridgeRuntime.h"

UHLAStructFactory& UHLAStructFactory::Get()
{
	return FSimBridgeRuntimeModule::Get().GetStructFactory();
}

void UHLAStructFactory::RegisterStruct(const FString& StructFOMName, FHLAStructTypeInfo StructInfo)
{
	UScriptStruct* ScriptStruct = StructInfo.GetScriptStruct();
	HLAStructNameRegistry.Add(StructFOMName, StructInfo);
	HLAStructScriptRegistry.Add(ScriptStruct, StructInfo);
}

void UHLAStructFactory::EnqueueRegistration(const FString& StructFOMName, FHLAStructTypeInfo StructInfo)
{
	GetPendingStructRegistrations().Add({ StructFOMName, StructInfo });
}

void UHLAStructFactory::FlushPendingRegistrations()
{
	for (auto& Pair : GetPendingStructRegistrations())
	{
		RegisterStruct(Pair.Key, Pair.Value);
	}

	GetPendingStructRegistrations().Empty();
}
