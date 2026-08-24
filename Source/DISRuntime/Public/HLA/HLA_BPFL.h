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
	UFUNCTION(BlueprintCallable, Category = "HLA")
	static FInstancedStruct ConvertHLAValueToStruct(const FString& FOMTypeName, UHLAValue* Value);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* ConvertStructToHLAValue(const FInstancedStruct& Instance);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* ConvertDoubleToHLAValue(const double& DoubleVal);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* ConvertInt64ToHLAValue(const int64& IntVal);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* ConvertStringToHLAValue(const FString& StringVal);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* ConvertBoolToHLAValue(const bool& BoolVal);

	static UHLAValue* ConvertUInt64ToHLAValue(const uint64& UIntVal);
};
