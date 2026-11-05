// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DISEditor.h"

//Project headers
#include "DISEditorCommands.h"
#include "DISEditorStyle.h"
#include "DISEnumerationMappingsFactory.h"
#include "DISPluginSettings.h"
#include "DISPluginSettingsCustomization.h"
#include "HLASubscriptionMappingsFactory.h"

//Unreal Engine headers
#include "ISettingsModule.h"
#include "ToolMenus.h"

static const FName UEOpenDISEditorTabName("DISEditor");

#define LOCTEXT_NAMESPACE "FDISEditor"

void FDISEditorModule::StartupModule()
{
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->RegisterSettings("DISPlugin", "DISSettingsSection", "GRILL DIS Settings",
			LOCTEXT("DISSettingsName", "DIS Settings"),
			LOCTEXT("DISSettingsDescription", "Configure the project DIS settings"),
			GetMutableDefault<UDISPluginSettings>());
	}

	FDISEditorStyle::Initialize();
	FDISEditorStyle::ReloadTextures();

	FDISEditorCommands::Register();

	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

	TSharedRef<IAssetTypeActions> ACT_UDISEnumerationMappingsDatabase = MakeShareable(new UDISEnumerationMappingsDatabase);
	AssetTools.RegisterAssetTypeActions(ACT_UDISEnumerationMappingsDatabase);

	TSharedRef<IAssetTypeActions> ACT_UHLAHLASubscriptionMappingsDatabase = MakeShareable(new UHLASubscriptionMappingsDatabase);
	AssetTools.RegisterAssetTypeActions(ACT_UHLAHLASubscriptionMappingsDatabase);

	FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
	PropertyModule.RegisterCustomClassLayout(UDISPluginSettings::StaticClass()->GetFName(), FOnGetDetailCustomizationInstance::CreateStatic(&FDISPluginSettingsCustomization::MakeInstance));
}

void FDISEditorModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	if (UObjectInitialized())
	{
		if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
		{
			SettingsModule->UnregisterSettings("DISPlugin", "DISSettingsSection", "GRILL DIS Settings");
		}
	}

	UToolMenus::UnRegisterStartupCallback(this);

	UToolMenus::UnregisterOwner(this);

	FDISEditorStyle::Shutdown();

	FDISEditorCommands::Unregister();
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FDISEditorModule, DISEditor)