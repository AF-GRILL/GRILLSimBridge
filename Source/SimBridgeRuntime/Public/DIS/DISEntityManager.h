// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "DISClassEnumMappings.h"
#include "EnumsAndStructs/DISEnumsAndStructs.h"
#include "PDUMasterInclude.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

//Generated header
#include "DISEntityManager.generated.h"

//Forward declarations
class ASimBridgeGameManager;
class UDISReceiveComponent;
class AGeoReferencingSystem;
class UPDUProcessor;

DECLARE_LOG_CATEGORY_EXTERN(LogDISEntityManager, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoSpecificEntityDetonationPDUReceived, FDetonationPDU, DetonationPDU);

USTRUCT()
struct FInitialDISConditions
{
	GENERATED_BODY()

	UPROPERTY()
	FEntityStatePDU EntityStatePDU;
	UPROPERTY()
	bool SpawnedFromNetwork;

	FInitialDISConditions()
	{
		EntityStatePDU = FEntityStatePDU();
		SpawnedFromNetwork = false;
	}

	FInitialDISConditions(FEntityStatePDU EntityStatePDU, bool SpawnedFromNetwork)
	{
		this->EntityStatePDU = EntityStatePDU;
		this->SpawnedFromNetwork = SpawnedFromNetwork;
	}
};

UCLASS(meta = (BlueprintSpawnableComponent))
class SIMBRIDGERUNTIME_API UDISEntityManager : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// Begin USubsystem
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;
	void OnWorldBeginPlay(UWorld& InWorld) override;
	void OnWorldEndPlay(UWorld& InWorld) override;
	void Tick(float DeltaTime) override;
	TStatId GetStatId() const override;
	// End USubsystem

	TMap<TWeakObjectPtr<AActor>, FInitialDISConditions> InitialEntityConditions;

	/**
	 * Called after a Detonation PDU is received that is not owned by a specific entity.
	 * Passes the Detonation PDU that was received as a parameter.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL SimBridge|DIS|DIS Entity Manager|Events")
	FNoSpecificEntityDetonationPDUReceived OnNoSpecificEntityDetonationPDUReceived;

	/**
	 * Delegates the given Entity State PDU to the appropriate DIS Entity actor.
	 * @param EntityStatePDUIn The Entity State PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleEntityStatePDU(FEntityStatePDU EntityStatePDUIn);
	/**
	 * Delegates the given Entity State Update PDU to the appropriate DIS Entity actor.
	 * @param EntityStateUpdatePDUIn The Entity State Update PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleEntityStateUpdatePDU(FEntityStateUpdatePDU EntityStateUpdatePDUIn);
	/**
	 * Delegates the given Fire PDU to the appropriate DIS Entity actor.
	 * @param FirePDUIn The Fire PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleFirePDU(FFirePDU FirePDUIn);
	/**
	 * Delegates the given Detonation PDU to the appropriate DIS Entity actor.
	 * @param DetonationPDUIn The Detonation PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleDetonationPDU(FDetonationPDU DetonationPDUIn);
	/**
	 * Delegates the given Remove Entity PDU to the appropriate DIS Entity actor.
	 * @param RemoveEntityPDUIn The Remove Entity PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleRemoveEntityPDU(FRemoveEntityPDU RemoveEntityPDUIn);
	/**
	 * Delegates the given Stop/Freeze PDU to the appropriate DIS Entity actor.
	 * @param StopFreezePDUIn The Stop/Freeze PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleStopFreezePDU(FStopFreezePDU StopFreezePDUIn);
	/**
	 * Delegates the given Start/Resume PDU to the appropriate DIS Entity actor.
	 * @param StartResumePDUIn The Start/Resume PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleStartResumePDU(FStartResumePDU StartResumePDUIn);
	/**
	 * Delegates the given ElectromagneticEmissions PDU to the appropriate DIS Entity actor.
	 * @param ElectromagneticEmissionsPDUIn The ElectromagneticEmissions PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleElectromagneticEmissionsPDU(FElectromagneticEmissionsPDU ElectromagneticEmissionsPDUIn);
	/**
	 * Delegates the given Designator PDU to the appropriate DIS Entity actor.
	 * @param DesignatorPDUIn The Designator PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleDesignatorPDU(FDesignatorPDU DesignatorPDUIn);
	/**
	 * Delegates the given Signa PDU to the appropriate DIS Entity actor.
	 * @param SignalPDUIn The Signa PDU to pass to the appropriate entity.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	void HandleSignalPDU(FSignalPDU SignalPDUIn);

	/**
	 * Adds a new entry to the DIS Entity map.
	 * Returns whether or not the addition to the map was successful.
	 * @param EntityIDToAdd The Entity ID to key the given entity under in the map.
	 * @param EntityToAdd The entity to add to the entity map.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	bool AddDISEntityToMap(FEntityID EntityIDToAdd, AActor* EntityToAdd);
	/**
	 * Removes the entry correlating to the given Entity ID from the DIS Entity map.
	 * Returns whether or not an entry was removed.
	 * @param EntityIDToRemove The Entity ID of the DIS entity that needs removed from the entity map.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	bool RemoveDISEntityFromMap(FEntityID EntityIDToRemove);

protected:
	UFUNCTION()
	void HandleOnDISEntityDestroyed(AActor* DestroyedActor);

	/**
	 * The mapping between DIS Wildcards and corresponding entity actors.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	TMap<FEntityType, TSoftClassPtr<AActor>> WildcardMappings;
	/**
	 * The mapping between DIS Enumerations and corresponding entity classes.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	TMap<FEntityType, TSoftClassPtr<AActor>> DISClassMappings;
	/**
	 * The mapping between DIS Entity IDs and corresponding entity actors.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "GRILL SimBridge|DIS|DIS Entity Manager")
	TMap<FEntityID, AActor*> DISActorMappings;

private:
	UFUNCTION()
	void HandleDISExerciseIDUpdated(int32 NewExerciseID);
	UFUNCTION()
	void HandleDISSiteIDUpdated(int32 NewSiteID);
	UFUNCTION()
	void HandleDISApplicationIDUpdated(int32 NewApplicationID);

	void BindAllPduProcessorEvents();
	void UnbindAllPduProcessorEvents();
	void SetupDISClassMappings(TArray<FDISClassEnumStruct> DISClassEnumArray);
	void SpawnNewEntityFromEntityState(FEntityStatePDU EntityStatePDUIn);
	UDISReceiveComponent* GetAssociatedDISComponent(FEntityID EntityIDIn);
	UPROPERTY()
	TObjectPtr<AGeoReferencingSystem> GeoReferencingSystem;
	TObjectPtr<UPDUProcessor> PduProcessor;

	int32 ExerciseID = 0;
	int32 SiteID = 0;
	int32 ApplicationID = 0;
};