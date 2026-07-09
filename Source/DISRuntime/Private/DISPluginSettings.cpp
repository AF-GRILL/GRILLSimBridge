// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "DISPluginSettings.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"

#define LOCTEXT_NAMESPACE "DISPluginSettings"

UDISPluginSettings::UDISPluginSettings(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

FName UDISPluginSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}

FText UDISPluginSettings::GetSectionText() const
{
	return NSLOCTEXT("DISPlugin", "DISSettingsSection", "GRILL DIS Settings");
}

void UDISPluginSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr)
		? PropertyChangedEvent.MemberProperty->GetFName()
		: NAME_None;

	if (MemberPropertyName == GET_MEMBER_NAME_CHECKED(UDISPluginSettings, FOMFilePath))
	{
		FilePathUpdated = true;
	}
	else
	{
		FiltersUpdated = true;
	}
}

void UDISPluginSettings::SettingsApplied()
{
	FilePathUpdated = false;
	FiltersUpdated = false;
}

#undef LOCTEXT_NAMESPACE