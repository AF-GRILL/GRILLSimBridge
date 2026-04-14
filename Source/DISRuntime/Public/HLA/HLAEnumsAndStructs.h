// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/RtiConfiguration.h>

//#include "Kismet/KismetStringLibrary.h"
#include "CoreMinimal.h"
#include "HLAEnumsAndStructs.generated.h"

USTRUCT(BlueprintType)
struct FFederateExecution
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
    FString FederateName = "Unreal Engine Federate";
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
    FString FederateType = "GRILL Federate";
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
    FString FederationName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|Structs")
    TArray<FString> AdditionalFomModules;

    FFederateExecution()
    {
        FederateName = "Unreal Engine Federate";
        FederateType = "GRILL Federate";
        FederationName = "";
        AdditionalFomModules = TArray<FString>();
    }

    FFederateExecution(FString FederateName, FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules)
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