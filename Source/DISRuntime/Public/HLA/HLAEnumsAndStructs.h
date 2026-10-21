// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include <RTI/RtiConfiguration.h>
#include "HLAEnumsAndStructs.generated.h"

USTRUCT(BlueprintType)
struct FHLAPropertyData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	FString Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	UHLAValue* Data;

	FHLAPropertyData()
	{
		Name = FString();
		Data = nullptr;
	}

	FHLAPropertyData(FString Name, UHLAValue* Data)
	{
		this->Name = Name;
		this->Data = Data;
	}
};

USTRUCT(BlueprintType)
struct FHLAPropertyDataWithDataType
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	FString Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	FString DataType;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	UHLAValue* Data;

	FHLAPropertyDataWithDataType()
	{
		Name = FString();
		DataType = FString();
		Data = nullptr;
	}

	FHLAPropertyDataWithDataType(FHLAPropertyData PropertyData, FString DataType)
	{
		this->Name = PropertyData.Name;
		this->DataType = DataType;
		this->Data = PropertyData.Data;
	}

	FHLAPropertyDataWithDataType(FString Name, FString DataType, UHLAValue* Data)
	{
		this->Name = Name;
		this->DataType = DataType;
		this->Data = Data;
	}
};

USTRUCT(BlueprintType)
struct FFederationExecution
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs", meta = (Tooltip = "The name of this federate. A GUID will be appended to it to avoid duplicates."))
		FString FederateName = "GRILL Federate";
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
		FString FederateType = "Unreal Engine Federate";
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
		FString FederationName = "GRILL Unreal Federation";
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs",
		meta = (DisplayName = "Additional FOM Modules", Tooltip = "The file paths on the RTI machine for the FOMs associated with this Federation Execution."))
		TArray<FString> AdditionalFomModules;

	FFederationExecution()
	{
		FederateName = "GRILL Federate";
		FederateType = "Unreal Engine Federate";
		FederationName = "GRILL Unreal Federation";
		AdditionalFomModules = TArray<FString>();
	}

	FFederationExecution(FString FederateName, FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules)
	{
		this->FederateName = FederateName;
		this->FederateType = FederateType;
		this->FederationName = FederationName;
		this->AdditionalFomModules = AdditionalFomModules;
	}
};

USTRUCT(BlueprintType)
struct FRtiConfiguration
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	FString ConfigurationName;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|Structs",
		Meta = (Tooltip = "The IP Address of the RTI"))
	FString RtiIpAddress;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|Structs",
		Meta = (Tooltip = "The Port of the RTI. Valid Port ranges are from 1024 to 65535.", UIMin = 1024, UIMax = 65535, ClampMin = 1024, ClampMax = 65535))
	int32 RtiPort;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	FString AdditionalSettings;

	FRtiConfiguration()
	{
		ConfigurationName = "GRILL RTI Config";
		RtiIpAddress = "127.0.0.1";
		RtiPort = 3000;
		AdditionalSettings = "";
	}

	FRtiConfiguration(FString ConfigurationName, FString RtiIpAddress, int32 RtiPort, FString AdditionalSettings)
	{
		this->ConfigurationName = ConfigurationName;
		this->RtiIpAddress = RtiIpAddress;
		this->RtiPort = RtiPort;
		this->AdditionalSettings = AdditionalSettings;
	}

	rti1516_2025::RtiConfiguration GetConfiguration() const
	{
		rti1516_2025::RtiConfiguration OutRtiConfig;

		OutRtiConfig.withConfigurationName(*ConfigurationName);
		OutRtiConfig.withRtiAddress(*FString::Printf(TEXT("%s:%d"), *RtiIpAddress, RtiPort));
		OutRtiConfig.withAdditionalSettings(*AdditionalSettings);

		return OutRtiConfig;
	}
};