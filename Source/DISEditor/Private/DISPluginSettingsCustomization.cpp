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
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);

    IDetailCategoryBuilder& Category = DetailBuilder.EditCategory("HLA");

	TArray<TSharedRef<IPropertyHandle>> DISSettingsProperties;
	Category.GetDefaultProperties(DISSettingsProperties, true, true);

	TSharedPtr<IPropertyHandle> GenerateFomDataTypesProperty = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UDISPluginSettings, GenerateFomDataTypesButton));
	GenerateFomDataTypesProperty->MarkHiddenByCustomization();

	HLAFomManager& fomManager = FDISRuntimeModule::Get().GetFomManager();
	const UDISPluginSettings* disSettings = GetDefault<UDISPluginSettings>();

	for (TSharedPtr<IPropertyHandle> Property : DISSettingsProperties)
	{
		if (Property->GetProperty() == GenerateFomDataTypesProperty->GetProperty())
		{
			Category.AddCustomRow(LOCTEXT("GenerateFomDataTypesLabel", "Generate FOM Data Types"), false)
				//TODO .IsEnabled(SetupForPlatformAttribute)
				.ValueContent()
				[
					SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							SNew(SButton)
								.Text(LOCTEXT("GenerateFomDataTypesButton", "Generate FOM Data Types"))
								.ToolTipText(LOCTEXT("GenerateFomDataTypesButton_Tooltip", "Generates data types for the FOM at the supplied path. Removes all generated FOM code and recreates it at the supplied path."))
								.OnClicked_Lambda([this, &fomManager, disSettings]() 
									{
										fomManager.GenerateFomDataTypes(disSettings->FOMFilePath.FilePath);
										return FReply::Handled();
									})
						]
				];
		}
		else
		{
			Category.AddProperty(Property);
		}
	}
}

#undef LOCTEXT_NAMESPACE