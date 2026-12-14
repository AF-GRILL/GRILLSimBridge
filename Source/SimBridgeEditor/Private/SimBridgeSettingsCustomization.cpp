// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "SimBridgeSettingsCustomization.h"

//Project headers
#include "SimBridgeSettings.h"
#include "SimBridgeRuntime.h"
#include "HLA/HLAFomManager.h"

//Unreal Engine headers
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "UObject/SoftObjectPath.h"

#define LOCTEXT_NAMESPACE "SimBridgeSettingsCustomization"

void FSimBridgeSettingsCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	IDetailCategoryBuilder& category = DetailBuilder.EditCategory("HLA");

	TArray<TSharedRef<IPropertyHandle>> disSettingsProperties;
	category.GetDefaultProperties(disSettingsProperties, true, true);

	TSharedPtr<IPropertyHandle> generateFomDataTypesProperty = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(USimBridgeSettings, GenerateFomDataTypesButton));
	generateFomDataTypesProperty->MarkHiddenByCustomization();

	HLAFomManager& fomManager = FSimBridgeRuntimeModule::Get().GetFomManager();
	USimBridgeSettings* disSettings = GetMutableDefault<USimBridgeSettings>();

	for (TSharedPtr<IPropertyHandle> property : disSettingsProperties)
	{
		if (property->GetProperty() == generateFomDataTypesProperty->GetProperty())
		{
			category.AddCustomRow(LOCTEXT("GenerateFomDataTypesLabel", "Generate FOM Data Types"), false)
				.ValueContent()
				[
					SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							SNew(SButton)
								.Text(LOCTEXT("GenerateFomDataTypesButton", "Generate FOM Data Types"))
								.ToolTipText(LOCTEXT("GenerateFomDataTypesButton_Tooltip", "Generates data types for the FOM at the supplied paths. Removes all generated FOM code and recreates it."))
								.IsEnabled_Lambda([disSettings]()
									{
										return (disSettings->GetFilePathsUpdated());
									})
								.OnClicked_Lambda([this, &fomManager, disSettings]()
									{
										TArray<FFilePath> fomFilePaths = disSettings->GetFullFOMFilePaths();
										if (!HLACodeGenerator::CompareStoredHashes(fomFilePaths))
										{
											//Refresh the Registry and regenerate the code if the hashed file has changed
											fomManager.ClearAllFomTypesFromRegistry();

											for (FFilePath fomToLoad : fomFilePaths)
											{
												fomManager.LoadFomXmlIntoRegistry(fomToLoad.FilePath);
											}

											fomManager.GenerateFomCode(fomFilePaths);
										}
										else
										{
											FMessageDialog::Open(
												EAppMsgType::Ok,
												FText::FromString(TEXT("Nothing generated. Given FOM(s) match those used in already generated code.")),
												FText::FromString(TEXT("GRILL SimBridge - HLA Code Generation"))
											);
										}

										disSettings->SettingsApplied();
										return FReply::Handled();
									})
						]
				];
		}
		else
		{
			category.AddProperty(property);
		}
	}
}

#undef LOCTEXT_NAMESPACE