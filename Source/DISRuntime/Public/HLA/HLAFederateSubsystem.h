// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/Typedefs.h>

#include "CoreMinimal.h"
#include "HLA/HLAFomManager.h"
#include "HLA/HLATypeDecoder.h"
#include "HLAFederateSubsystem.generated.h"

//Forward declarations
class UHLAFederateAmbassador;

DECLARE_LOG_CATEGORY_EXTERN(LogFederateSubsystem, Log, All);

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
	// End USubsystem

	void HandleAttributeUpdate();

public:
	UHLAFederateAmbassador* FederateAmbassador = nullptr;
	TMap<FString, AActor*> ObjectInstanceActorMap;
	bool FederateConnected = false;

private:
	UHLAFomManager* FomManager = nullptr;
	UHLATypeDecoder* Decoder = nullptr;
};
