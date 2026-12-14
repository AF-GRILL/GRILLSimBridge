// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "DIS/PDUs/GRILL_PDU.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"

//Third party headers
#include <dis6/EntityInformationFamilyPdu.h>

//Generated header
#include "GRILL_EntityInformationFamilyPDU.generated.h"

USTRUCT(BlueprintType)
struct FEntityInformationFamilyPDU : public FPDU
{
	GENERATED_BODY()

	FEntityInformationFamilyPDU() : FPDU()
	{

	}

	virtual ~FEntityInformationFamilyPDU() {}

	void SetupFromOpenDIS(const DIS::EntityInformationFamilyPdu& EntityInfoFamilyPDUIn)
	{
		FPDU::SetupFromOpenDIS(EntityInfoFamilyPDUIn);
	}

	void ToOpenDIS(DIS::EntityInformationFamilyPdu& EntityInfoFamilyPDUOut)
	{
		FPDU::ToOpenDIS(EntityInfoFamilyPDUOut);
	}

	virtual TArray<uint8> ToBytes() override
	{
		DIS::DataStream buffer(DIS::BIG);

		//marshal
		DIS::EntityInformationFamilyPdu entityInfoFamilyPDU;

		ToOpenDIS(entityInfoFamilyPDU);
		entityInfoFamilyPDU.marshal(buffer);

		return FPDU::DISDataStreamToBytes(buffer);
	}
};