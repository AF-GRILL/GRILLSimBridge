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
		//Append the location of the OpenDIS6.dll within the plugin folder
		FString openDISPluginDir = GrillDIS->GetBaseDir().Append("\\Source\\ThirdParty\\Binaries\\Win64\\dis\\OpenDIS6.dll");
		DisDllHandle = FPlatformProcess::GetDllHandle(*openDISPluginDir);
		//Append the location of the HLA librti1516_2025vc143.dll within the plugin folder
		FString hlaRtiPluginDir = GrillDIS->GetBaseDir().Append("\\Source\\ThirdParty\\Binaries\\Win64\\hla\\librti1516_2025vc143.dll");
		HlaRtiDllHandle = FPlatformProcess::GetDllHandle(*hlaRtiPluginDir);
		//Append the location of the HLA libfedtime1516_2025vc143.dll within the plugin folder
		FString hlaFedPluginDir = GrillDIS->GetBaseDir().Append("\\Source\\ThirdParty\\Binaries\\Win64\\hla\\libfedtime1516_2025vc143.dll");
		HlaFedDllHandle = FPlatformProcess::GetDllHandle(*hlaFedPluginDir);
	}
}

void FDISRuntimeModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	//Free the loaded OpenDIS6 DLL
	FPlatformProcess::FreeDllHandle(DisDllHandle);
	//Free the loaded HLA RTI DLL
	FPlatformProcess::FreeDllHandle(HlaRtiDllHandle);
	//Free the loaded HLA Fed DLL
	FPlatformProcess::FreeDllHandle(HlaFedDllHandle);
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FDISRuntimeModule, DISRuntime)