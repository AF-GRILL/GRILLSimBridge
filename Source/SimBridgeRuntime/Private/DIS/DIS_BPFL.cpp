// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DIS/DIS_BPFL.h"

//Unreal Engine headers
#include "DeadReckoning_BPFL.h"
#include "GeoReferencingSystem.h"
#include "Geospatial_BPFL.h"

DEFINE_LOG_CATEGORY(LogDIS_BPFL);

bool UDIS_BPFL::DeadReckonEntityStatePDU(const FEntityStatePDU EntityPDUToDeadReckon, float DeltaTime, FEntityStatePDU& DeadReckonedEntityPDU)
{
	DeadReckonedEntityPDU = EntityPDUToDeadReckon;
	DeadReckonedEntityPDU.Timestamp.IncrementTimestamp(DeltaTime);

	//If the entity is frozen, don't update dead reckoning
	if (EntityPDUToDeadReckon.EntityAppearance.IsFrozen)
	{
		return false;
	}

	FVector deadReckonedEcefLocation = EntityPDUToDeadReckon.EcefLocation;
	FRotator deadReckonedPsiThetaPhiRadians = EntityPDUToDeadReckon.EntityOrientation;
	FVector deadReckonedLinearVelocity = EntityPDUToDeadReckon.EntityLinearVelocity;
	if (UDeadReckoning_BPFL::PerformDeadReckoning(EntityPDUToDeadReckon.EcefLocation, EntityPDUToDeadReckon.EntityOrientation, EntityPDUToDeadReckon.EntityLinearVelocity, EntityPDUToDeadReckon.DeadReckoningParameters, DeltaTime,
		deadReckonedEcefLocation, deadReckonedPsiThetaPhiRadians, deadReckonedLinearVelocity))
	{
		DeadReckonedEntityPDU.EcefLocation = deadReckonedEcefLocation;
		DeadReckonedEntityPDU.EntityOrientation = deadReckonedPsiThetaPhiRadians;
		DeadReckonedEntityPDU.EntityLinearVelocity = deadReckonedLinearVelocity;

		return true;
	}
	else
	{
		return false;
	}
}

void UDIS_BPFL::GetUnrealRotationFromEntityStatePdu(const FEntityStatePDU EntityStatePdu, AGeoReferencingSystem* GeoReferencingSystem, FRotator& UnrealRotation)
{
	if (!IsValid(GeoReferencingSystem))
	{
		UnrealRotation = FRotator(0, 0, 0);
		UE_LOG(LogDIS_BPFL, Warning, TEXT("Invalid GeoReference was passed to get Unreal rotation from. Returning Unreal rotation of (0, 0, 0)."));
		return;
	}

	FPsiThetaPhi PsiThetaPhiRadians = FPsiThetaPhi(EntityStatePdu.EntityOrientation);

	FGeographicCoordinates LatLonAltDegreesMeters;
	UGeospatial_BPFL::CalculateLatLonAltitudeFromEcefXYZ(EntityStatePdu.EcefLocation, LatLonAltDegreesMeters);

	UGeospatial_BPFL::GetUnrealRotationFromPsiThetaPhiRadiansAtLatLon(PsiThetaPhiRadians, LatLonAltDegreesMeters, GeoReferencingSystem, UnrealRotation);
}

void UDIS_BPFL::GetUnrealLocationFromEntityStatePdu(const FEntityStatePDU EntityStatePdu, AGeoReferencingSystem* GeoReferencingSystem, FVector& UnrealLocation)
{
	if (!IsValid(GeoReferencingSystem))
	{
		UnrealLocation = FVector(0, 0, 0);
		UE_LOG(LogDIS_BPFL, Warning, TEXT("Invalid GeoReference was passed to get Unreal location from. Returning Unreal location of (0, 0, 0)."));
		return;
	}

	GeoReferencingSystem->ECEFToEngine(EntityStatePdu.EcefLocation, UnrealLocation);
}

void UDIS_BPFL::GetUnrealLocationAndRotationFromEntityStatePdu(const FEntityStatePDU EntityStatePdu, AGeoReferencingSystem* GeoReferencingSystem, FVector& UnrealLocation, FRotator& UnrealRotation)
{
	if (!IsValid(GeoReferencingSystem))
	{
		UnrealLocation = FVector(0, 0, 0);
		UnrealRotation = FRotator(0, 0, 0);
		UE_LOG(LogDIS_BPFL, Warning, TEXT("Invalid GeoReference was passed to get Unreal location and rotation from. Returning location and rotation of (0, 0, 0)."));
		return;
	}

	GetUnrealLocationFromEntityStatePdu(EntityStatePdu, GeoReferencingSystem, UnrealLocation);
	GetUnrealRotationFromEntityStatePdu(EntityStatePdu, GeoReferencingSystem, UnrealRotation);
}