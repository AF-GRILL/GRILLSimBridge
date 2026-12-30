// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "PDUs/EntityInfoFamily/GRILL_EntityStatePDU.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

//Generated header
#include "DIS_BPFL.generated.h"

//Forward declarations
class AGeoReferencingSystem;

DECLARE_LOG_CATEGORY_EXTERN(LogDIS_BPFL, Log, All);

/**
 * 
 */
UCLASS()
class SIMBRIDGERUNTIME_API UDIS_BPFL : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Performs dead reckoning on the given Entity PDU.
	 * @param EntityPDUToDeadReckon The Entity State PDU to perform dead reckoning on.
	 * @param DeltaTime The time elapsed in seconds that dead reckoning should be calculated for.
	 * @param DeadReckonedEntityPDU The resulting dead reckoned EntityStatePDU that contains all of the dead reckoning information.
	 * @return Returns whether or not dead reckoning was successfully performed.
	*/
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|DIS|DIS BPFL")
	static bool DeadReckonEntityStatePDU(const FEntityStatePDU EntityPDUToDeadReckon, float DeltaTime, FEntityStatePDU& DeadReckonedEntityPDU);

	/**
	 * Get Unreal rotation from a DIS entity state PDU
	 * @param EntityStatePdu The DIS PDU struct indicating the current state of the DIS entity
	 * @param GeoReferencingSystem The GeoReferencing Subsystem reference.
	 * @param UnrealRotation The rotation of the entity in Unreal
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|DIS|DIS BPFL")
	static void GetUnrealRotationFromEntityStatePdu(const FEntityStatePDU EntityStatePdu, AGeoReferencingSystem* GeoReferencingSystem, FRotator& UnrealRotation);

	/**
	 * Gets the Unreal X, Y, Z coordinates of the entity from the given ECEF values in the DIS entity state pdu. Values returned change depending on if GeoReferencing Subsystem is set to Flat Earth or Round Earth.
	 * @param EntityStatePdu The DIS PDU struct indicating the current state of the DIS entity
	 * @param GeoReferencingSystem The GeoReferencing Subsystem reference.
	 * @param UnrealLocation The resulting Unreal XYZ location of the entity in Unreal units
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|DIS|DIS BPFL")
	static void GetUnrealLocationFromEntityStatePdu(const FEntityStatePDU EntityStatePdu, AGeoReferencingSystem* GeoReferencingSystem, FVector& UnrealLocation);

	/**
	 * Gets the Unreal X, Y, Z coordinates and rotation from a DIS entity state PDU. Location values returned change depending on if GeoReferencing Subsystem is set to Flat Earth or Round Earth.
	 * @param EntityStatePdu The DIS PDU struct indicating the current state of the DIS entity
	 * @param GeoReferencingSystem The GeoReferencing Subsystem reference.
	 * @param UnrealLocation The location of the entity in Unreal
	 * @param UnrealRotation The rotation of the entity in Unreal
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|DIS|DIS BPFL")
	static void GetUnrealLocationAndRotationFromEntityStatePdu(const FEntityStatePDU EntityStatePdu, AGeoReferencingSystem* GeoReferencingSystem, FVector& UnrealLocation, FRotator& UnrealRotation);
};
