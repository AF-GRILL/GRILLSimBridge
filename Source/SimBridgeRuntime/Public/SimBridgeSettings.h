// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPath.h"

//Generated header
#include "SimBridgeSettings.generated.h"

UCLASS(Config = Game, DefaultConfig)
class SIMBRIDGERUNTIME_API USimBridgeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

	USimBridgeSettings(const FObjectInitializer& ObjectInitializer);

	// Begin UDeveloperSettings Interface
	virtual FName GetCategoryName() const override;
#if WITH_EDITOR
	virtual FText GetSectionText() const override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	void SettingsApplied();

	/**
	 * Gets all of the FOM full file paths.
	 * @return All of the FOM full file paths.
	 */
	TArray<FFilePath> GetFullFOMFilePaths() const;

	/**
	 * Converts the given file path to a full file path.
	 * @param FilePath The file path to convert to a full file path.
	 */
	static FFilePath ToFullPath(const FFilePath& FilePath);

	bool GetFilePathsUpdated()
	{
		return FilePathUpdated;
	}

#if WITH_EDITORONLY_DATA
	// Dummy parameters used to hook the editor UI
	/**
	 * Generate FOM Data Types Button.
	 * Button intended to allow the user to choose when FOM data types get regenerated.
	 */
	UPROPERTY(EditAnywhere, AdvancedDisplay, transient, Category = "HLA")
	FString GenerateFomDataTypesButton;
#endif

private:
	/**
	 * The file paths for the FOMs that this HLA Federate should know about. FOMs are loaded in array order.
	 * Duplicate data type entries are ignored.
	 * Duplicate Objects and Interactions have their attributes and parameters unioned.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "HLA", meta = (FilePathFilter = "xml", RelativeToGameDir, DisplayName = "FOM File Paths"))
	TArray<FFilePath> FOMFilePaths;

	bool FilePathUpdated = false;
};