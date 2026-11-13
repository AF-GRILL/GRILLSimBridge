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
	/**
	 * Takes in a UHLAValue and returns an HLA struct representation of it based on the given FOM Type Name.
	 * @param FOMTypeName The name of a data type in the FOM that the UHLAValue should be converted to. This should be the name of an array type, fixed record, or variant record.
	 * @param Value The UHLAValue to convert.
	 * @return An instanced struct of the converted UHLAVAlue. Returns an empty instanced struct if no struct of the given name is found.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static FInstancedStruct MakeStructFromHLAValue(const FString FOMTypeName, const UHLAValue* Value);

	/**
	 * Takes in an instanced struct and returns a UHLAValue representation of it.
	 * @param Instance The instanced struct to convert to a UHLAValue.
	 * @return The UHLAValue representation. Returns a nullptr if no struct represented by the given FInstancedStruct is found.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromStruct(const FInstancedStruct Instance);

	/**
	 * Makes a UHLAValue from the given double value.
	 * @param DoubleVal The double to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromDouble(const double DoubleVal);

	/**
	 * Makes a UHLAValue from the given double array.
	 * @param DoubleArray The double array to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromDoubleArray(const TArray<double> DoubleArray);

	/**
	 * Makes a UHLAValue from the given int value.
	 * @param IntVal The int to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromInt64(const int64 IntVal);

	/**
	 * Makes a UHLAValue from the given int array.
	 * @param IntArray The int array to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromIntArray(const TArray<int64> IntArray);

	/**
	 * Makes a UHLAValue from the given FString value.
	 * @param StringVal The FString to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromString(const FString StringVal);

	/**
	 * Makes a UHLAValue from the given FString array.
	 * @param StringArray The FString array to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromStringArray(const TArray<FString> StringArray);

	/**
	 * Makes a UHLAValue from the given bool value.
	 * @param BoolVal The bool to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromBool(const bool BoolVal);

	/**
	 * Makes a UHLAValue from the given bool array.
	 * @param BoolArray The bool array to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static UHLAValue* MakeHLAValueFromBoolArray(const TArray<bool> BoolArray);

	/**
	 * Makes a UHLAValue from the given uint64 value.
	 * @param UIntVal The uint to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	static UHLAValue* MakeHLAValueFromUInt64(const uint64 UIntVal);

	/**
	 * Makes a UHLAValue from the given uint64 array.
	 * @param UIntArray The uint array to make a UHLAVAlue with.
	 * @return The UHLAValue.
	 */
	static UHLAValue* MakeHLAValueFromUInt64Array(const TArray<uint64> UIntArray);

	/**
	 * Converts a given string to an array of bytes.
	 * @param StringToConvert The string to convert to an array of bytes.
	 * @return The byte array representation of the string.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static TArray<uint8> MakeByteArrayFromString(const FString StringToConvert);

	/**
	 * Converts a given array of bytes to a string.
	 * @param ByteArray The bytes to convert to a string.
	 * @return The string representation of the byte array.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|UHLAValue Conversions")
	static FString MakeStringFromByteArray(const TArray<uint8> ByteArray);
};
