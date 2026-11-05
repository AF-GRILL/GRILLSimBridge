// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "StructUtils/InstancedStruct.h"

//Generated header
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
	/// <summary>
	/// Takes in a UHLAValue and returns an HLA struct representation of it based on the given FOM Type Name.
	/// </summary>
	/// <param name="FOMTypeName">The name of a data type in the FOM that the UHLAValue should be converted to. This should be the name of an array type, fixed record, or variant record.</param>
	/// <param name="Value">The UHLAValue to convert.</param>
	/// <returns>An instanced struct of the converted UHLAVAlue. Returns an empty instanced struct if no struct of the given name is found.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static FInstancedStruct MakeStructFromHLAValue(const FString& FOMTypeName, const UHLAValue* Value);

	/// <summary>
	/// Takes in an instanced struct and returns a UHLAValue representation of it.
	/// </summary>
	/// <param name="Instance">The instanced struct to convert to a UHLAValue.</param>
	/// <returns>The UHLAValue representation. Returns a nullptr if no struct represented by the given FInstancedStruct is found.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromStruct(const FInstancedStruct& Instance);

	/// <summary>
	/// Makes a UHLAValue from the given double value.
	/// </summary>
	/// <param name="DoubleVal">The double to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromDouble(const double& DoubleVal);

	/// <summary>
	/// Makes a UHLAValue from the given double array.
	/// </summary>
	/// <param name="DoubleArray">The double array to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromDoubleArray(const TArray<double>& DoubleArray);

	/// <summary>
	/// Makes a UHLAValue from the given int value.
	/// </summary>
	/// <param name="IntVal">The int to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromInt64(const int64& IntVal);

	/// <summary>
	/// Makes a UHLAValue from the given int array.
	/// </summary>
	/// <param name="IntArray">The int array to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromIntArray(const TArray<int64>& IntArray);

	/// <summary>
	/// Makes a UHLAValue from the given FString value.
	/// </summary>
	/// <param name="StringVal">The FString to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromString(const FString& StringVal);

	/// <summary>
	/// Makes a UHLAValue from the given FString array.
	/// </summary>
	/// <param name="StringArray">The FString array to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromStringArray(const TArray<FString>& StringArray);

	/// <summary>
	/// Makes a UHLAValue from the given bool value.
	/// </summary>
	/// <param name="BoolVal">The bool to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromBool(const bool& BoolVal);

	/// <summary>
	/// Makes a UHLAValue from the given bool array.
	/// </summary>
	/// <param name="BoolArray">The bool array to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromBoolArray(const TArray<bool>& BoolArray);

	/// <summary>
	/// Makes a UHLAValue from the given uint64 value.
	/// </summary>
	/// <param name="UIntVal">The uint to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	static UHLAValue* MakeHLAValueFromUInt64(const uint64& UIntVal);

	/// <summary>
	/// Makes a UHLAValue from the given uint64 array.
	/// </summary>
	/// <param name="UIntArray">The uint array to make a UHLAVAlue with.</param>
	/// <returns>The UHLAValue.</returns>
	static UHLAValue* MakeHLAValueFromUInt64Array(const TArray<uint64>& UIntArray);
};
