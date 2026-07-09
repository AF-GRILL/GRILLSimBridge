// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "Engine/DeveloperSettings.h"
#include "IDetailCustomization.h"
#include "DISPluginSettings.generated.h"

UENUM()
enum class EClassFilter : uint8
{
    GenerateAll,
    IgnoreBlacklisted,
    OnlyWhitelisted
};

UCLASS(Config=Game, DefaultConfig)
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

    UPROPERTY(Config, EditAnywhere, Category="HLA", meta = (FilePathFilter = "xml"))
    FFilePath FOMFilePath;

    UPROPERTY(Config, EditAnywhere, Category = "HLA|CodeGen")
    EClassFilter ObjectFilter = EClassFilter::GenerateAll;
    UPROPERTY(Config, EditAnywhere, Category = "HLA|CodeGen", 
        meta = (Tooltip = "Full FOM class names for the HLA Objects to whitelist. Example object name: HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human", EditCondition = "ObjectFilter == EClassFilter::OnlyWhitelisted"))
    TArray<FString> ObjectClassWhitelist;
    UPROPERTY(Config, EditAnywhere, Category = "HLA|CodeGen", 
        meta = (Tooltip = "Full FOM class names for the HLA Objects to blacklist. Example object name: HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human", EditCondition = "ObjectFilter == EClassFilter::IgnoreBlacklisted"))
    TArray<FString> ObjectClassBlacklist;

    UPROPERTY(Config, EditAnywhere, Category = "HLA|CodeGen")
    EClassFilter InteractionFilter = EClassFilter::GenerateAll;
    UPROPERTY(Config, EditAnywhere, Category = "HLA|CodeGen", 
        meta = (Tooltip = "Full FOM class names for the HLA Interactions to whitelist. Example interaction name: HLAinteractionRoot.Detonation.Explosion", EditCondition = "InteractionFilter == EClassFilter::OnlyWhitelisted"))
    TArray<FString> InteractionClassWhitelist;
    UPROPERTY(Config, EditAnywhere, Category = "HLA|CodeGen", 
        meta = (Tooltip = "Full FOM class names for the HLA Interactions to blacklist. Example interaction name: HLAinteractionRoot.Detonation.Explosion", EditCondition = "InteractionFilter == EClassFilter::IgnoreBlacklisted"))
    TArray<FString> InteractionClassBlacklist;

    bool FilePathUpdated = false;
    bool FiltersUpdated = false;

#if WITH_EDITORONLY_DATA
    // Dummy parameters used to hook the editor UI
    /** Generate FOM Data Types Button.
     *  Button intended to allow the user to choose when FOM data types get regenerated.
     */
    UPROPERTY(EditAnywhere, AdvancedDisplay, transient, Category = "HLA")
    FString GenerateFomDataTypesButton;
#endif
};