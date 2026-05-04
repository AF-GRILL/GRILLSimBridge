// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "DISRuntime.h"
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
	}
}

void FDISRuntimeModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	//Free the loaded OpenDIS6 DLL
	FPlatformProcess::FreeDllHandle(DisDllHandle);
	//Free the loaded HLA FedProClient DLLs
	FPlatformProcess::FreeDllHandle(HlaRtiDllHandle);
	FPlatformProcess::FreeDllHandle(HlaFedDllHandle);
	FPlatformProcess::FreeDllHandle(HlaShimHandle);
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FDISRuntimeModule, DISRuntime)