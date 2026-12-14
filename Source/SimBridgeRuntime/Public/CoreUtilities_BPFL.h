// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

//Generated header
#include "CoreUtilities_BPFL.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCoreUtilities_BPFL, Log, All);

/**
 *
 */
UCLASS()
class SIMBRIDGERUNTIME_API UCoreUtilities_BPFL : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Converts a given string to an array of bytes.
	 * @param StringToConvert The string to convert to an array of bytes.
	 * @return The byte array representation of the string.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|Core Utilities")
	static TArray<uint8> MakeByteArrayFromString(const FString StringToConvert);

	/**
	 * Converts a given array of bytes to a string.
	 * @param ByteArray The bytes to convert to a string.
	 * @return The string representation of the byte array.
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|Core Utilities")
	static FString MakeStringFromByteArray(const TArray<uint8> ByteArray);
};
