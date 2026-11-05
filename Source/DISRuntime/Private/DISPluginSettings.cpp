// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DISPluginSettings.h"

#define LOCTEXT_NAMESPACE "DISPluginSettings"

UDISPluginSettings::UDISPluginSettings(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

FName UDISPluginSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}

#if WITH_EDITOR
FText UDISPluginSettings::GetSectionText() const
{
	return NSLOCTEXT("DISPlugin", "DISSettingsSection", "GRILL DIS Settings");
}

void UDISPluginSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	FName MemberPropertyName = (PropertyChangedEvent.MemberProperty)
		? PropertyChangedEvent.MemberProperty->GetFName()
		: NAME_None;

	if (MemberPropertyName == GET_MEMBER_NAME_CHECKED(UDISPluginSettings, FOMFilePaths))
	{
		FilePathUpdated = true;
	}
}
#endif

void UDISPluginSettings::SettingsApplied()
{
	FilePathUpdated = false;
}

#undef LOCTEXT_NAMESPACE