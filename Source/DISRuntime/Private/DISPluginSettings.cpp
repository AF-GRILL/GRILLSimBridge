// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DISPluginSettings.h"

#define LOCTEXT_NAMESPACE "DISPluginSettings"

UDISPluginSettings::UDISPluginSettings(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{}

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

FFilePath UDISPluginSettings::ToFullPath(const FFilePath& FilePath)
{
	// If StoredPath is already absolute, it is returned unchanged
	FString fullFilePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), FilePath.FilePath);
	FPaths::NormalizeFilename(fullFilePath);
	return FFilePath(fullFilePath);
}

TArray<FFilePath> UDISPluginSettings::GetFullFOMFilePaths() const
{
	TArray<FFilePath> fullFomPaths;
	fullFomPaths.Reserve(FOMFilePaths.Num());
	for (const FFilePath& filePath : FOMFilePaths)
	{
		if (filePath.FilePath.IsEmpty())
		{
			continue;
		}

		fullFomPaths.Add(FFilePath(ToFullPath(filePath)));
	}
	return fullFomPaths;
}

#undef LOCTEXT_NAMESPACE