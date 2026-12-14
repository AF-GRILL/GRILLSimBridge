// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "SimBridgeEditor.h"

//Project headers
#include "SimBridgeEditorCommands.h"
#include "SimBridgeEditorStyle.h"
#include "DISEnumerationMappingsFactory.h"
#include "SimBridgeSettings.h"
#include "SimBridgeSettingsCustomization.h"
#include "HLASubscriptionMappingsFactory.h"

//Unreal Engine headers
#include "ISettingsModule.h"
#include "ToolMenus.h"

static const FName UEOpenSimBridgeEditorTabName("SimBridgeEditor");

#define LOCTEXT_NAMESPACE "FSimBridgeEditor"

void FSimBridgeEditorModule::StartupModule()
{
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->RegisterSettings("SimBridgePlugin", "SimBridgeSettingsSection", "GRILL SimBridge Settings",
			LOCTEXT("SimBridgeSettingsName", "SimBridge Settings"),
			LOCTEXT("SimBridgeSettingsDescription", "Configure the project SimBridge settings"),
			GetMutableDefault<USimBridgeSettings>());
	}

	FSimBridgeEditorStyle::Initialize();
	FSimBridgeEditorStyle::ReloadTextures();

	FSimBridgeEditorCommands::Register();

	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

	TSharedRef<IAssetTypeActions> ACT_UDISEnumerationMappingsDatabase = MakeShareable(new UDISEnumerationMappingsDatabase);
	AssetTools.RegisterAssetTypeActions(ACT_UDISEnumerationMappingsDatabase);

	TSharedRef<IAssetTypeActions> ACT_UHLAHLASubscriptionMappingsDatabase = MakeShareable(new UHLASubscriptionMappingsDatabase);
	AssetTools.RegisterAssetTypeActions(ACT_UHLAHLASubscriptionMappingsDatabase);

	FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
	PropertyModule.RegisterCustomClassLayout(USimBridgeSettings::StaticClass()->GetFName(), FOnGetDetailCustomizationInstance::CreateStatic(&FSimBridgeSettingsCustomization::MakeInstance));
}

void FSimBridgeEditorModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	if (UObjectInitialized())
	{
		if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
		{
			SettingsModule->UnregisterSettings("SimBridgePlugin", "SimBridgeSettingsSection", "GRILL SimBridge Settings");
		}
	}

	UToolMenus::UnRegisterStartupCallback(this);

	UToolMenus::UnregisterOwner(this);

	FSimBridgeEditorStyle::Shutdown();

	FSimBridgeEditorCommands::Unregister();
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FSimBridgeEditorModule, SimBridgeEditor)