// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DISRuntime.h"

//Project headers
#include "DISPluginSettings.h"
#include "HLA/HLACodeGenerator.h"

//Unreal Engine headers
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UObject/SoftObjectPath.h"
#include "Windows/WindowsPlatformProcess.h"

#define LOCTEXT_NAMESPACE "FDISRuntime"

namespace
{
	void* LoadRequiredDll(const FString& Dir, const TCHAR* Name)
	{
		const FString FullPath = FPaths::Combine(Dir, Name);
		void* Handle = FPlatformProcess::GetDllHandle(*FullPath);

		UE_CLOG(!Handle, LogTemp, Fatal, TEXT("DISRuntime: failed to load required DLL %s (exists=%d, GetLastError=%u)"),
			*FullPath, FPaths::FileExists(FullPath), FPlatformMisc::GetLastError());

		return Handle;
	}
}

void FDISRuntimeModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	//Get the location of the GRILL DIS Plugin folder
	TSharedPtr<IPlugin> grillDIS = IPluginManager::Get().FindPlugin("GRILLDISForUnreal");

	if (grillDIS)
	{
		//Get the path to the DIS binaries folder and add it to DLL search path
		const FString binariesDir = grillDIS->GetBaseDir().Append("\\Source\\ThirdParty\\Binaries\\Win64");
		const FString disDir = FPaths::Combine(binariesDir, TEXT("dis"));
		const FString hlaDir = FPaths::Combine(binariesDir, TEXT("hla"));

		FPlatformProcess::PushDllDirectory(*disDir);
		//Load the DIS DLLs
		DisDllHandle = LoadRequiredDll(disDir, TEXT("OpenDIS6.dll"));
		FPlatformProcess::PopDllDirectory(*disDir);

		//Get the path to the HLA binaries folder and add it to DLL search path
		FPlatformProcess::PushDllDirectory(*hlaDir);
		//Load HLA DLLs
		HlaProtobufDllHandle = LoadRequiredDll(hlaDir, TEXT("libprotobuf.dll"));
		HlaFedDllHandle = LoadRequiredDll(hlaDir, TEXT("libfedtime1516_2025vc143.dll"));
		HlaRtiDllHandle = LoadRequiredDll(hlaDir, TEXT("librti1516_2025vc143.dll"));
		HlaShimHandle = LoadRequiredDll(hlaDir, TEXT("HLAShim.dll"));
		FPlatformProcess::PopDllDirectory(*hlaDir);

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

#if WITH_EDITOR
			//Only generate code in editor. Don't in packaged builds.
			if (!HLACodeGenerator::CompareStoredHashes(fomFilePaths))
			{
				FomManager->GenerateFomCode(fomFilePaths);
			}
#endif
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

	//Free the loaded HLA DLLs
	FPlatformProcess::FreeDllHandle(HlaShimHandle);
	FPlatformProcess::FreeDllHandle(HlaRtiDllHandle);
	FPlatformProcess::FreeDllHandle(HlaFedDllHandle);
	//Free the loaded OpenDIS6 DLL
	FPlatformProcess::FreeDllHandle(DisDllHandle);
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