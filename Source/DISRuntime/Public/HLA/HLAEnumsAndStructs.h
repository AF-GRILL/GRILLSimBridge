// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAValue.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Third party headers
#include <RTI/RtiConfiguration.h>

//Generated header
#include "HLAEnumsAndStructs.generated.h"

/// <summary>
/// Container for attribute and parameter data in HLA Objects and Interactions.
/// </summary>
USTRUCT(BlueprintType)
struct FHLAPropertyData
{
	GENERATED_BODY()

	/** The name of the attribute or parameter as it appears in the FOM. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
	FString Name;
	/** Generic holder for the data contained in the attribute or parameter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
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

/// <summary>
/// Container for attribute and parameter data in HLA Objects and Interactions. Also contains the data's data type.
/// </summary>
USTRUCT(BlueprintType)
struct FHLAPropertyDataWithDataType
{
	GENERATED_BODY()

	/** The name of the attribute or parameter as it appears in the FOM. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
	FString Name;
	/** The data type of the attribute or parameter as it appears in the FOM. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
	FString DataType;
	/** Generic holder for the data contained in the attribute or parameter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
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

/// <summary>
/// Container for Federation Execution settings.
/// </summary>
USTRUCT(BlueprintType)
struct FFederationExecution
{
	GENERATED_BODY()

	/** The name to give to this Federate. Needs to be a unique identifier. If it is not unique, a GUID will be appended to it on attempting to connect to the RTI. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
	FString FederateName;
	/** The name for the type of Federate this is. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
	FString FederateType;
	/** The name of the Federation that this Federate should join. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
	FString FederationName;
	/** All of the FOMs that this Federate cares about. The RTI reads these files to know what it needs to establish. File paths should be relative to the machine the RTI is running on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs", meta = (DisplayName = "Additional FOM Modules"))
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

/// <summary>
/// Unreal Engine friendly container for the rti1516_2025::RtiConfiguration class.
/// </summary>
USTRUCT(BlueprintType)
struct FRtiConfiguration
{
	GENERATED_BODY()

	/** Name of an RTI-defined configuration to use. May be empty to use the RTI's default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
	FString ConfigurationName;
	/** RTI address, in whatever format the RTI expects (ex: "host:port"). */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|HLA|Structs", meta = (DisplayName = "RTI Address"))
	FString RtiAddress;
	/** RTI-specific additional settings. Format is defined by the RTI implementation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|Structs")
	FString AdditionalSettings;

	FRtiConfiguration()
	{
		ConfigurationName = FString();
		RtiAddress = TEXT("127.0.0.1:3000");
		AdditionalSettings = FString();
	}

	FRtiConfiguration(const FString& ConfigurationName, const FString& RtiAddress, const FString& AdditionalSettings)
	{
		this->ConfigurationName = ConfigurationName;
		this->RtiAddress = RtiAddress;
		this->AdditionalSettings = AdditionalSettings;
	}

	/// <summary>
	/// Gets this FRtiConfiguration as an rti1516_2025::RtiConfiguration.
	/// </summary>
	/// <returns>The rti1516_2025::RtiConfiguration representation of this struct.</returns>
	rti1516_2025::RtiConfiguration GetConfiguration() const
	{
		rti1516_2025::RtiConfiguration outRtiConfig = rti1516_2025::RtiConfiguration::createConfiguration();

		if (!ConfigurationName.IsEmpty())
		{
			outRtiConfig.withConfigurationName(*ConfigurationName);
		}

		if (!RtiAddress.IsEmpty())
		{
			outRtiConfig.withRtiAddress(*RtiAddress);
		}

		if (!AdditionalSettings.IsEmpty())
		{
			outRtiConfig.withAdditionalSettings(*AdditionalSettings);
		}

		return outRtiConfig;
	}
};