// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "DIS/PDUs/SimManagementFamily/GRILL_SimulationManagementFamilyPDU.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"

//Third party headers
#include <dis6/StartResumePdu.h>

//Generated header
#include "GRILL_StartResumePDU.generated.h"

USTRUCT(BlueprintType)
struct FStartResumePDU : public FSimulationManagementFamilyPDU
{
	GENERATED_BODY()

	/** The real-world time at which the entity/exercise is to start/resume in the exercise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL SimBridge|DIS|Structs|PDUs|StartResume")
		FClockTime RealWorldTime;
	/** The shared time being simulated within a simulation exercise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL SimBridge|DIS|Structs|PDUs|StartResume")
		FClockTime SimulationTime;
	/** The specific and unique start/resume request being made by the simulation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "4294967295"), Category = "GRILL SimBridge|DIS|Structs|PDUs|StartResume")
		int64 RequestID;

	FStartResumePDU() : FSimulationManagementFamilyPDU()
	{
		PduType = EPDUType::Start_Resume;

		RequestID = 0;
	}

	virtual ~FStartResumePDU() {}

	void SetupFromOpenDIS(const DIS::StartResumePdu& StartResumePDUIn)
	{
		FSimulationManagementFamilyPDU::SetupFromOpenDIS(StartResumePDUIn);

		// Start/Resume PDU specific
		DIS::ClockTime tempRealWorldTime = StartResumePDUIn.getRealWorldTime();
		DIS::ClockTime tempSimulationTime = StartResumePDUIn.getRealWorldTime();

		RealWorldTime.Hour = tempRealWorldTime.getHour();
		RealWorldTime.TimePastHour = tempRealWorldTime.getTimePastHour();

		SimulationTime.Hour = tempSimulationTime.getHour();
		SimulationTime.TimePastHour = tempSimulationTime.getTimePastHour();

		RequestID = StartResumePDUIn.getRequestID();
	}

	void ToOpenDIS(DIS::StartResumePdu& StartResumePDUOut)
	{
		FSimulationManagementFamilyPDU::ToOpenDIS(StartResumePDUOut);

		//Inherited PDU setup
		StartResumePDUOut.setReceivingEntityID(ReceivingEntityID.ToOpenDIS());
		StartResumePDUOut.setOriginatingEntityID(OriginatingEntityID.ToOpenDIS());

		// Specific PDU setup
		StartResumePDUOut.setRealWorldTime(RealWorldTime.ToOpenDIS());
		StartResumePDUOut.setSimulationTime(SimulationTime.ToOpenDIS());
		StartResumePDUOut.setRequestID(RequestID);
	}

	virtual TArray<uint8> ToBytes() override
	{
		DIS::DataStream buffer(DIS::BIG);

		//marshal
		DIS::StartResumePdu startResumePDU;

		ToOpenDIS(startResumePDU);
		startResumePDU.marshal(buffer);

		return FPDU::DISDataStreamToBytes(buffer);
	}
};