// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine includes
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPath.h"

//Generated header
#include "DISPluginSettings.generated.h"

UCLASS(Config = Game, DefaultConfig)
class DISRUNTIME_API UDISPluginSettings : public UDeveloperSettings
{
	GENERATED_BODY()

	UDISPluginSettings(const FObjectInitializer& ObjectInitializer);

	// Begin UDeveloperSettings Interface
	virtual FName GetCategoryName() const override;
#if WITH_EDITOR
	virtual FText GetSectionText() const override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	void SettingsApplied();

	/** 
	 * The file paths for the FOMs that this HLA Federate should know about. FOMs are loaded in array order. 
	 * Duplicate data type entries are ignored. 
	 * Duplicate Objects and Interactions have their attributes and parameters unioned. 
	 */
	UPROPERTY(Config, EditAnywhere, Category = "HLA", meta = (FilePathFilter = "xml", DisplayName = "FOM File Paths"))
	TArray<FFilePath> FOMFilePaths;

	bool FilePathUpdated = false;

#if WITH_EDITORONLY_DATA
	// Dummy parameters used to hook the editor UI
	/**
	 * Generate FOM Data Types Button.
	 * Button intended to allow the user to choose when FOM data types get regenerated.
	 */
	UPROPERTY(EditAnywhere, AdvancedDisplay, transient, Category = "HLA")
	FString GenerateFomDataTypesButton;
#endif
};