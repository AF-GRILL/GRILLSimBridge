// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "StructUtils/InstancedStruct.h"
#include "HLA_BPFL.generated.h"

//Forward declarations
class UHLAValue;

DECLARE_LOG_CATEGORY_EXTERN(LogHLA_BPFL, Log, All);

/**
 *
 */
UCLASS()
class DISRUNTIME_API UHLA_BPFL : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// UHLAValue -> struct, type known only by FOM name (case 2)
	UFUNCTION(BlueprintCallable, Category = "HLA")
	static FInstancedStruct ConvertHLAValueToStruct(const FString& FOMTypeName, UHLAValue* Value);

	// struct -> UHLAValue, type erased via FInstancedStruct (case 3)
	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* ConvertStructToHLAValue(const FInstancedStruct& Instance);
};
