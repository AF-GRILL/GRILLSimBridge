// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "AssetTypeActions_Base.h"
#include "HLA/HLAObjectHandleMappings.h"
#include "HLAObjectHandleMappingsFactory.generated.h"

/**
 * 
 */
UCLASS()
class DISEDITOR_API UHLAObjectHandleMappingsFactory : public UFactory
{
	GENERATED_BODY()
	
public:
	UHLAObjectHandleMappingsFactory();

	/* Creates the asset inside the UE4 Editor */
	virtual UObject* FactoryCreateNew(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn) override;
};

class UHLAObjectHandleMappingsDatabase : public FAssetTypeActions_Base {
public:
	virtual FText GetName() const override { return FText::FromString("HLA Object Handle Mappings"); }
	virtual uint32 GetCategories() override { return EAssetTypeCategories::Blueprint;; }
	virtual FColor GetTypeColor() const override { return FColor(127, 255, 255); }
	virtual FText GetAssetDescription(const FAssetData& AssetData) const override { return FText::FromString("Mappings between HLA Object Handles and Unreal Engine actors."); }
	virtual UClass* GetSupportedClass() const override { return UHLAObjectHandleMappings::StaticClass(); }
};