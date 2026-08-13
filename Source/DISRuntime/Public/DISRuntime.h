// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLA/HLAFomManager.h"
#include "HLA/HLAInteractionFactory.h"
#include "HLA/HLAObjectClassFactory.h"
#include "HLA/HLAStructFactory.h"
#include "Modules/ModuleManager.h"

class DISRUNTIME_API FDISRuntimeModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FDISRuntimeModule& Get();
	HLAFomManager& GetFomManager();
	UHLAInteractionFactory& GetInteractionFactory();
	UHLAObjectClassFactory& GetObjectClassFactory();
	UHLAStructFactory& GetStructFactory();

protected:
	void* DisDllHandle;
	void* HlaRtiDllHandle;
	void* HlaFedDllHandle;
	void* HlaShimHandle;
	TUniquePtr<HLAFomManager> FomManager;
	TWeakObjectPtr<UHLAInteractionFactory> InteractionFactory;
	TWeakObjectPtr<UHLAObjectClassFactory> ObjectClassFactory;
	TWeakObjectPtr<UHLAStructFactory> StructFactory;
};
