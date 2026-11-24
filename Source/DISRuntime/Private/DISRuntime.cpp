// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DISRuntime.h"

//Project headers
#include "DISPluginSettings.h"
#include "HLA/HLACodeGenerator.h"

//Unreal Engine headers
#include "Interfaces/IPluginManager.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"
#include "Windows/WindowsPlatformProcess.h"

#define LOCTEXT_NAMESPACE "FDISRuntime"

void FDISRuntimeModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	//Get the location of the GRILL DIS Plugin folder
	TSharedPtr<IPlugin> grillDIS = IPluginManager::Get().FindPlugin("GRILLDISForUnreal");

	if (grillDIS)
	{
		//Get the path to the DIS binaries folder and add it to DLL search path
		FString disBinariesDir = grillDIS->GetBaseDir().Append("\\Source\\ThirdParty\\Binaries\\Win64\\dis");
		FPlatformProcess::PushDllDirectory(*disBinariesDir);

		//Load the DIS DLLs
		DisDllHandle = FPlatformProcess::GetDllHandle(TEXT("OpenDIS6.dll"));

		//Get the path to the HLA binaries folder and add it to DLL search path
		FString hlaBinariesDir = grillDIS->GetBaseDir().Append("\\Source\\ThirdParty\\Binaries\\Win64\\hla");
		FPlatformProcess::PushDllDirectory(*hlaBinariesDir);

		//Load HLA DLLs
		HlaRtiDllHandle = FPlatformProcess::GetDllHandle(TEXT("librti1516_2025vc143.dll"));
		HlaFedDllHandle = FPlatformProcess::GetDllHandle(TEXT("libfedtime1516_2025vc143.dll"));
		HlaShimHandle = FPlatformProcess::GetDllHandle(TEXT("HLAShim.dll"));

		const UDISPluginSettings* disSettings = GetDefault<UDISPluginSettings>();
		FomManager = MakeUnique<HLAFomManager>();
		InteractionFactory = NewObject<UHLAInteractionFactory>(GetTransientPackageAsObject());
		InteractionFactory->AddToRoot();
		InteractionFactory->FlushPendingRegistrations();
		ObjectClassFactory = NewObject<UHLAObjectFactory>(GetTransientPackageAsObject());
		ObjectClassFactory->AddToRoot();
		ObjectClassFactory->FlushPendingRegistrations();
		StructFactory = NewObject<UHLAStructFactory>(GetTransientPackageAsObject());
		StructFactory->AddToRoot();
		StructFactory->FlushPendingRegistrations();

		TArray<FFilePath> fomFilePaths = disSettings->GetFullFOMFilePaths();
		if (!fomFilePaths.IsEmpty())
		{
			FomManager->ClearAllFomTypesFromRegistry();

			for (FFilePath fomToLoad : fomFilePaths)
			{
				FomManager->LoadFomXmlIntoRegistry(fomToLoad.FilePath);
			}

			if (!HLACodeGenerator::CompareStoredHashes(fomFilePaths))
			{
				FomManager->GenerateFomCode(fomFilePaths);
			}
		}
	}
}

void FDISRuntimeModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	if (InteractionFactory.IsValid())
	{
		InteractionFactory->RemoveFromRoot();
		InteractionFactory = nullptr;
	}

	if (ObjectClassFactory.IsValid())
	{
		ObjectClassFactory->RemoveFromRoot();
		ObjectClassFactory = nullptr;
	}

	if (StructFactory.IsValid())
	{
		StructFactory->RemoveFromRoot();
		StructFactory = nullptr;
	}

	//Free the loaded OpenDIS6 DLL
	FPlatformProcess::FreeDllHandle(DisDllHandle);
	//Free the loaded HLA DLLs
	FPlatformProcess::FreeDllHandle(HlaRtiDllHandle);
	FPlatformProcess::FreeDllHandle(HlaFedDllHandle);
	FPlatformProcess::FreeDllHandle(HlaShimHandle);
}

FDISRuntimeModule& FDISRuntimeModule::Get()
{
	return FModuleManager::LoadModuleChecked<FDISRuntimeModule>("DISRuntime");
}

HLAFomManager& FDISRuntimeModule::GetFomManager()
{
	return *FomManager;
}

UHLAInteractionFactory& FDISRuntimeModule::GetInteractionFactory()
{
	check(InteractionFactory.IsValid());
	return *InteractionFactory;
}

UHLAObjectFactory& FDISRuntimeModule::GetObjectClassFactory()
{
	check(ObjectClassFactory.IsValid());
	return *ObjectClassFactory;
}

UHLAStructFactory& FDISRuntimeModule::GetStructFactory()
{
	check(StructFactory.IsValid());
	return *StructFactory;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FDISRuntimeModule, DISRuntime)