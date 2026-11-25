// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DISPluginSettings.h"

//Unreal Engine headers
#include "Misc/Paths.h"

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

static FString StagedName(int32 Index, const FString& FullPath)
{
	return FString::Printf(TEXT("%02d_%s"), Index, *FPaths::GetCleanFilename(FullPath));
}

static FString GetStagedFomDir() 
{
	//The location FOM XMLs are staged by Build.cs.
	return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("FOMXMLs"));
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

#if WITH_EDITOR
		//Read the originals as is
		fullFomPaths.Add(ToFullPath(filePath));
#else
		//Packaged builds: read the copy staged by Build.cs.
		fullFomPaths.Add(FFilePath(FPaths::Combine(GetStagedFomDir(), StagedName(fullFomPaths.Num(), filePath.FilePath))));
#endif
	}

	return fullFomPaths;
}

#undef LOCTEXT_NAMESPACE