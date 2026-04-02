// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/TypeDefs.h>

#include "CoreMinimal.h"
#include "HLATypeRegistryDefs.h"
#include "HLAFederateSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogFederateSubsystem, Log, All);

//Forward declarations
class UHLAFederateAmbassador;
class UHLARTISubsystem;
class UHLAFomManager;
class UHLATypeDecoder;

USTRUCT()
struct FInitialHLAConditions
{
	GENERATED_BODY()

	rti1516_2025::ObjectInstanceHandle HlaObjectInstanceHandle;

	UPROPERTY()
	bool SpawnedFromNetwork;

	FInitialHLAConditions()
	{
		HlaObjectInstanceHandle = rti1516_2025::ObjectInstanceHandle();
		SpawnedFromNetwork = false;
	}

	FInitialHLAConditions(rti1516_2025::ObjectInstanceHandle HlaObjectInstanceHandle, bool SpawnedFromNetwork)
	{
		this->HlaObjectInstanceHandle = HlaObjectInstanceHandle;
		this->SpawnedFromNetwork = SpawnedFromNetwork;
	}
};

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

	TMap<AActor*, FInitialHLAConditions> InitialEntityConditions;

	void AddObjectHandleActorMapping(FString RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor, TArray<FString> AttributesToSubscribeTo);
	void HandleAttributeUpdate(rti1516_2025::ObjectInstanceHandle ObjectToUpdate, rti1516_2025::AttributeHandle AttributeToUpdate, rti1516_2025::VariableLengthData UpdatedValue);
	void SpawnNewHLAEntity(rti1516_2025::ObjectInstanceHandle NewObjectInstance, rti1516_2025::ObjectClassHandle ObjectClass, std::wstring ObjectInstanceName);
	bool AddHLAEntityToMap(rti1516_2025::ObjectInstanceHandle* NewObjectInstanceHandle, AActor* NewActor, FString NewObjectInstanceName);
	bool RemoveHLAEntityFromMap(rti1516_2025::ObjectInstanceHandle* ObjectInstanceToRemove);

	UHLAFederateAmbassador* FederateAmbassador = nullptr;
	TMap<rti1516_2025::ObjectClassHandle*, TSoftClassPtr<AActor>> ObjectHandleClassMap;
	TMap<rti1516_2025::ObjectInstanceHandle*, AActor*> ObjectInstanceActorMap;
	bool FederateConnected = false;

protected:
	UFUNCTION()
		void HandleOnHLAEntityDestroyed(AActor* DestroyedActor);

private:
	UFUNCTION()
		void HandleRtiConnectionUpdated(bool IsConnected);

	TMap<rti1516_2025::AttributeHandle*, HLAObjectAttribute> AttributeHandleMap;

	UWorld* WorldRef;
	UHLARTISubsystem* RtiSubsystem;
	UHLAFomManager* FomManager = nullptr;
	UHLATypeDecoder* Decoder = nullptr;
};
