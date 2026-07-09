// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "DISPluginSettingsCustomization.h"
#include "DISRuntime.h"
#include "DISPluginSettings.h"
#include "HLA/HLAFomManager.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"

#define LOCTEXT_NAMESPACE "DISPluginSettingsCustomization"

void FDISPluginSettingsCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
    IDetailCategoryBuilder& category = DetailBuilder.EditCategory("HLA");

	TArray<TSharedRef<IPropertyHandle>> disSettingsProperties;
	category.GetDefaultProperties(disSettingsProperties, true, true);

	TSharedPtr<IPropertyHandle> generateFomDataTypesProperty = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UDISPluginSettings, GenerateFomDataTypesButton));
	generateFomDataTypesProperty->MarkHiddenByCustomization();

	HLAFomManager& fomManager = FDISRuntimeModule::Get().GetFomManager();
	UDISPluginSettings* disSettings = GetMutableDefault<UDISPluginSettings>();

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
								.ToolTipText(LOCTEXT("GenerateFomDataTypesButton_Tooltip", "Generates data types for the FOM at the supplied path. Removes all generated FOM code and recreates it at the supplied path."))
								.IsEnabled_Lambda([disSettings]()
									{
										return (disSettings->FilePathUpdated || disSettings->FiltersUpdated);
									})
								.OnClicked_Lambda([this, &fomManager, disSettings]() 
									{
										FString fomFilePath = disSettings->FOMFilePath.FilePath;
										if (!HLACodeGenerator::CompareStoredHash(fomFilePath))
										{
											//Refresh the Registry and regenerate the code if the hashed file has changed
											fomManager.ClearAndLoadNewFomXmlIntoRegistry(fomFilePath);
											fomManager.GenerateFomCode(fomFilePath);
										}
										else if (disSettings->FiltersUpdated)
										{
											//Only regenerate the code if the classes/interactions to generate have been changed
											fomManager.GenerateFomCode(fomFilePath);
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