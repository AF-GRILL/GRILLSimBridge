// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "HLAInteractionClassData.h"
#include "HLAObjectClassData.h"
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
	static FInstancedStruct MakeStructFromHLAValue(const FString& FOMTypeName, const UHLAValue* Value);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromStruct(const FInstancedStruct& Instance);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromStructArray(const TArray<FInstancedStruct>& InstanceStructArray);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromDouble(const double& DoubleVal);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromDoubleArray(const TArray<double>& DoubleArray);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromInt64(const int64& IntVal);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromIntArray(const TArray<int64>& IntArray);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromString(const FString& StringVal);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromStringArray(const TArray<FString>& StringArray);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromBool(const bool& BoolVal);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	static UHLAValue* MakeHLAValueFromBoolArray(const TArray<bool>& BoolArray);

	static UHLAValue* MakeHLAValueFromUInt64(const uint64& UIntVal);
	static UHLAValue* MakeHLAValueFromUInt64Array(const TArray<uint64>& UIntArray);
};
