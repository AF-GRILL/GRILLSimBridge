// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "Engine/DeveloperSettings.h"
#include "IDetailCustomization.h"
#include "DISPluginSettings.generated.h"

UCLASS(Config=Game, DefaultConfig)
class UDISPluginSettings : public UDeveloperSettings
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
    UPROPERTY(Config, EditAnywhere, Category="HLA", meta = (FilePathFilter = "xml"))
    FFilePath FOMFilePath;

    UPROPERTY(Config, EditAnywhere, Category="HLA|CodeGen")
    TArray<FString> ObjectClassWhitelist;

    UPROPERTY(Config, EditAnywhere, Category = "HLA|CodeGen")
    TArray<FString> InteractionClassWhitelist;

#if WITH_EDITORONLY_DATA
    // Dummy parameters used to hook the editor UI
    /** Generate FOM Data Types Button.
     *  Button intended to allow the user to choose when FOM data types get regenerated.
     */
    UPROPERTY(EditAnywhere, AdvancedDisplay, transient, Category = "HLA")
    FString GenerateFomDataTypesButton;
#endif
};