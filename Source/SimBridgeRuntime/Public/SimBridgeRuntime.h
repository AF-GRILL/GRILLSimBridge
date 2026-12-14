// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLA/HLAFomManager.h"
#include "HLA/HLAInteractionFactory.h"
#include "HLA/HLAObjectFactory.h"
#include "HLA/HLAStructFactory.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class SIMBRIDGERUNTIME_API FSimBridgeRuntimeModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FSimBridgeRuntimeModule& Get();
	HLAFomManager& GetFomManager();
	UHLAInteractionFactory& GetInteractionFactory();
	UHLAObjectFactory& GetObjectClassFactory();
	UHLAStructFactory& GetStructFactory();

protected:
	void* DisDllHandle = nullptr;
	void* HlaProtobufDllHandle = nullptr;
	void* HlaRtiDllHandle = nullptr;
	void* HlaFedDllHandle = nullptr;
	void* HlaShimHandle = nullptr;
	TUniquePtr<HLAFomManager> FomManager;
	TWeakObjectPtr<UHLAInteractionFactory> InteractionFactory;
	TWeakObjectPtr<UHLAObjectFactory> ObjectClassFactory;
	TWeakObjectPtr<UHLAStructFactory> StructFactory;
};
