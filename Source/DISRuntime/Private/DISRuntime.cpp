// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "DISRuntime.h"
#include "DISPluginSettings.h"
#include "Interfaces/IPluginManager.h"
#include "Windows/WindowsPlatformProcess.h"

#define LOCTEXT_NAMESPACE "FDISRuntime"

void FDISRuntimeModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	//Get the location of the GRILL DIS Plugin folder
	TSharedPtr<IPlugin> GrillDIS = IPluginManager::Get().FindPlugin("GRILLDISForUnreal");

	if (GrillDIS)
	{
		//Get the path to the DIS binaries folder and add it to DLL search path
		FString DisBinariesDir = GrillDIS->GetBaseDir().Append("\\Source\\ThirdParty\\Binaries\\Win64\\dis");
		FPlatformProcess::PushDllDirectory(*DisBinariesDir);

		//Load the DIS DLLs
		DisDllHandle = FPlatformProcess::GetDllHandle(TEXT("OpenDIS6.dll"));

		//Get the path to the HLA binaries folder and add it to DLL search path
		FString HlaBinariesDir = GrillDIS->GetBaseDir().Append("\\Source\\ThirdParty\\Binaries\\Win64\\hla");
		FPlatformProcess::PushDllDirectory(*HlaBinariesDir);

		//Load FedProClient DLLs
		HlaRtiDllHandle = FPlatformProcess::GetDllHandle(TEXT("librti1516_2025vc143.dll"));
		HlaFedDllHandle = FPlatformProcess::GetDllHandle(TEXT("libfedtime1516_2025vc143.dll"));
		HlaShimHandle = FPlatformProcess::GetDllHandle(TEXT("HLAShim.dll"));

		const UDISPluginSettings* DISSettings = GetDefault<UDISPluginSettings>();
		FomManager = MakeUnique<HLAFomManager>();
		InteractionFactory = NewObject<UHLAInteractionFactory>(GetTransientPackage());
		InteractionFactory->AddToRoot();
		InteractionFactory->FlushPendingRegistrations();
		ObjectClassFactory = NewObject<UHLAObjectClassFactory>(GetTransientPackage());
		ObjectClassFactory->AddToRoot();
		ObjectClassFactory->FlushPendingRegistrations();

		if (!DISSettings->FOMFilePath.FilePath.IsEmpty())
		{
			FomManager->LoadFomXmlIntoRegistry(DISSettings->FOMFilePath.FilePath);
		}

		//TODO: Check hash before generating
		//FomManager->GenerateFomDataTypes(DISSettings->FOMFilePath.FilePath);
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

	//Free the loaded OpenDIS6 DLL
	FPlatformProcess::FreeDllHandle(DisDllHandle);
	//Free the loaded HLA FedProClient DLLs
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

UHLAObjectClassFactory& FDISRuntimeModule::GetObjectClassFactory()
{
	check(ObjectClassFactory.IsValid());
	return *ObjectClassFactory;
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FDISRuntimeModule, DISRuntime)