// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/RtiConfiguration.h>

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLAEnumsAndStructs.generated.h"

USTRUCT(BlueprintType)
struct FInteractionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
		FString InteractionName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
		TMap<FString, UHLAValue*> ParameterData;

	FInteractionData()
	{
		InteractionName = FString();
		ParameterData = TMap<FString, UHLAValue*>();
	}

	FInteractionData(FString InteractionName, TMap<FString, UHLAValue*> ParameterData)
	{
		this->InteractionName = InteractionName;
		this->ParameterData = ParameterData;
	}
};

USTRUCT(BlueprintType)
struct FAttributeData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	FString AttributeName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	FString AttributeDataType;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
	UHLAValue* AttributeData;

	FAttributeData()
	{
		AttributeName = FString();
		AttributeDataType = FString();
		AttributeData = nullptr;
	}

	FAttributeData(FString AttributeName, FString AttributeDataType, UHLAValue* AttributeData)
	{
		this->AttributeName = AttributeName;
		this->AttributeDataType = AttributeDataType;
		this->AttributeData = AttributeData;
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

		OutRtiConfig.withConfigurationName(std::wstring(*ConfigurationName));
		OutRtiConfig.withRtiAddress(std::wstring(*FString::Printf(TEXT("%s:%d"), *RtiIpAddress, RtiPort)));
		OutRtiConfig.withAdditionalSettings(std::wstring(*AdditionalSettings));

		return OutRtiConfig;
	}
};