// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/TypeDefs.h>

#include "CoreMinimal.h"
#include "HLAObjectHandleMappings.h"
#include "HLAFederateSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogFederateSubsystem, Log, All);

//Forward declarations
class UHLAFederateAmbassador;
class UHLARTISubsystem;
class UHLAFomManager;
class UHLATypeDecoder;

/**
 *
 */
UCLASS(meta = (BlueprintSpawnableComponent))
class DISRUNTIME_API UHLAFederateSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// Begin USubsystem
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;
	void OnWorldBeginPlay(UWorld& InWorld) override;
	// End USubsystem

	void AddObjectHandleActorMapping(FString RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor);
	void HandleAttributeUpdate(rti1516_2025::ObjectInstanceHandle ObjectToUpdate, rti1516_2025::AttributeHandle AttributeToUpdate, rti1516_2025::VariableLengthData UpdatedValue);

	UHLAFederateAmbassador* FederateAmbassador = nullptr;
	TMap<rti1516_2025::ObjectClassHandle*, TSoftClassPtr<AActor>> ObjectHandleClassMap;
	TMap<rti1516_2025::ObjectInstanceHandle*, AActor*> ObjectInstanceActorMap;
	bool FederateConnected = false;

private:
	void Setup(TArray<FHLAObjectActorStruct> HLAObjectActorArray);
	UHLARTISubsystem* RtiSubsystem;
	UHLAFomManager* FomManager = nullptr;
	UHLATypeDecoder* Decoder = nullptr;
};
