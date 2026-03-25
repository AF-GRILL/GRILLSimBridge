// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/TypeDefs.h>

#include "CoreMinimal.h"
#include "HLAFomManager.h"
#include "HLATypeDecoder.h"
#include "HLAFederateSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogFederateSubsystem, Log, All);

using namespace rti1516_2025;

//Forward declarations
class UHLAFederateAmbassador;

/**
 *
 */
UCLASS(meta = (BlueprintSpawnableComponent))
class DISRUNTIME_API UHLAFederateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Begin USubsystem
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;
	void AddObjectHandleActorMapping(ObjectClassHandle RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor);
	// End USubsystem

	void HandleAttributeUpdate(ObjectInstanceHandle ObjectToUpdate, AttributeHandle AttributeToUpdate, VariableLengthData UpdatedValue);

	UHLAFederateAmbassador* FederateAmbassador = nullptr;
	TMap<ObjectClassHandle*, TSoftClassPtr<AActor>> ObjectHandleClassMap;
	TMap<ObjectInstanceHandle*, AActor*> ObjectInstanceActorMap;
	bool FederateConnected = false;

private:
	UHLAFomManager* FomManager = nullptr;
	UHLATypeDecoder* Decoder = nullptr;
};
