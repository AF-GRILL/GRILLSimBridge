// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/TypeDefs.h>

#include "CoreMinimal.h"
#include "HLATypeRegistryDefs.h"
#include "HLAMapHandleHashing.h"
#include "HLAEnumsAndStructs.h"
#include "HLATypeDecoderValues.h"
#include "HLAFederateSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogFederateSubsystem, Log, All);

//Forward declarations
class HLAFederateAmbassador;
class UHLARTISubsystem;
class HLAFomManager;
class HLATypeDecoder;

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

//TODO: Should the Federate subsystem and RTI subsystem be combined? Initially kept separate to maintain all RTI info in between level swaps but Federate actor references need reset/remade after level swap...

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

	void AddFomXmlToRegistry(FString FilePath);
	void AddObjectHandleActorMapping(FString RtiObjectClassName, TSoftClassPtr<AActor> AssociatedActor, TArray<FString> AttributesToSubscribeTo);
	void AddInteractionParameterMapping(FString InteractionClassName, TArray<FString> ParametersToHandle);
	void HandleAttributeUpdate(const rti1516_2025::ObjectInstanceHandle& ObjectToUpdate, const rti1516_2025::AttributeHandle& AttributeToUpdate, const rti1516_2025::VariableLengthData& UpdatedValue);
	void ProvideAttributeValueUpdate(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes);
	void ReceiveInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	void ReceiveDirectedInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::ParameterHandleValueMap& ParameterValues);
	void SpawnNewHLAEntity(const rti1516_2025::ObjectInstanceHandle& NewObjectInstance, const rti1516_2025::ObjectClassHandle& ObjectClass, std::wstring ObjectInstanceName);
	bool AddHLAEntityToMap(const rti1516_2025::ObjectInstanceHandle& NewObjectInstanceHandle, AActor* NewActor, FString NewObjectInstanceName);
	bool RemoveHLAEntityFromMap(const rti1516_2025::ObjectInstanceHandle* ObjectInstanceToRemove);

	void ConnectToRtiAndFederationExecution(FRtiConfiguration RtiConnection, FFederationExecution FedEx);

	TSharedPtr<HLAFederateAmbassador> FederateAmbassador;
	TMap<rti1516_2025::ObjectClassHandle, TSoftClassPtr<AActor>> ObjectHandleClassMap;
	TMap<rti1516_2025::ObjectInstanceHandle, AActor*> ObjectInstanceActorMap;
	bool FederateConnected = false;

protected:
	UFUNCTION()
		void HandleOnHLAEntityDestroyed(AActor* DestroyedActor);

private:
	UFUNCTION()
		void HandleFederationExecutionUpdated(bool InFederationExecution);

	TArray<TypeDecoder::HLADecodedValue> DecodeInteractionParameters(const rti1516_2025::ParameterHandleValueMap& ParameterValues);

	TMap<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandleSet> ObjectAttributeHandleSetMap;
	TMap<rti1516_2025::AttributeHandle, HLAObjectAttribute> AttributeHandleMap;
	TMap<rti1516_2025::ParameterHandle, HLAInteractionParameter> ParameterHandleMap;

	UWorld* WorldRef;
	UHLARTISubsystem* RtiSubsystem;
	HLAFomManager* FomManager = nullptr;
	HLATypeDecoder* Decoder = nullptr;
};
