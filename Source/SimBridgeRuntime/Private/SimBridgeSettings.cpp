// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "SimBridgeSettings.h"

//Unreal Engine headers
#include "Misc/Paths.h"

#define LOCTEXT_NAMESPACE "SimBridgeSettings"

USimBridgeSettings::USimBridgeSettings(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{}

FName USimBridgeSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}

#if WITH_EDITOR
FText USimBridgeSettings::GetSectionText() const
{
	return NSLOCTEXT("SimBridge", "SimBridgeSettingsSection", "GRILL SimBridge Settings");
}

void USimBridgeSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	FName MemberPropertyName = (PropertyChangedEvent.MemberProperty)
		? PropertyChangedEvent.MemberProperty->GetFName()
		: NAME_None;

	if (MemberPropertyName == GET_MEMBER_NAME_CHECKED(USimBridgeSettings, FOMFilePaths))
	{
		FilePathUpdated = true;
	}
}
#endif

void USimBridgeSettings::SettingsApplied()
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

FFilePath USimBridgeSettings::ToFullPath(const FFilePath& FilePath)
{
	// If StoredPath is already absolute, it is returned unchanged
	FString fullFilePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), FilePath.FilePath);
	FPaths::NormalizeFilename(fullFilePath);
	return FFilePath(fullFilePath);
}

TArray<FFilePath> USimBridgeSettings::GetFullFOMFilePaths() const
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