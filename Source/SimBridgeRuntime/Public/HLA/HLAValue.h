// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLADataElementValue.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Generated header
#include "HLAValue.generated.h"

UCLASS(BlueprintType)
class UHLAValue : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Returns the raw HLADataElementValue
	 */
	HLADataElementValue AsRaw() const { return Value; };

	/**
	 * Returns the held value as a bool
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	bool AsBool() const { return CoerceBool(Value); };

	/**
	 * Returns the held value as a uint8
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	uint8 AsUInt8() const { return static_cast<uint8>(CoerceUInt(Value)); };

	/**
	 * Returns the held value as a uint64
	 */
	uint64 AsUInt64() const { return CoerceUInt(Value); }

	/**
	 * Returns the held value as an int32
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	int32 AsInt32() const { return static_cast<int32>(CoerceInt(Value)); };

	/**
	 * Returns the held value as an int64
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	int64 AsEnumValue() const
	{
		return static_cast<int64>(CoerceUInt(Value));
	}

	/**
	 * Returns the held value as an int64
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	int64 AsInt64() const { return CoerceInt(Value); };

	/**
	 * Returns the held value as a float
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	float AsFloat() const { return static_cast<float>(CoerceDouble(Value)); };

	/**
	 * Returns the held value as a double
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	double AsDouble() const { return CoerceDouble(Value); };

	/**
	 * Returns the held value as a string
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	FString AsString() const { return CoerceString(Value); };

	/**
	 * Returns the held value as a byte array
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|HLA|HLA Value")
	TArray<uint8> AsBytes() const
	{
		TArray<uint8> returnBytes;
		for (auto& element : ArrayElements)
		{
			returnBytes.Add(element->AsUInt8());
		}
		return returnBytes;
	}

	/**
	 * Sets the held value to that of the given HLADataElementValue.
	 * @param InValue The HLADataElementValue to set the held value to.
	 */
	void SetFromDataElementValue(HLADataElementValue InValue) { Value = InValue; }

	/**
	 * Sets the held value to that of the given uint64.
	 * @param InValue The uint64 to set the held value to.
	 */
	void SetFromUInt64(uint64_t InValue) { Value = InValue; }

	/**
	 * Sets the held value to that of the given int64.
	 * @param InValue The int64 to set the held value to.
	 */
	void SetFromInt64(int64_t InValue) { Value = InValue; }

	/**
	 * Sets the held value to that of the given double.
	 * @param InValue The double to set the held value to.
	 */
	void SetFromDouble(double InValue) { Value = InValue; }

	/**
	 * Sets the held value to that of the given FString.
	 * @param InValue The FString to set the held value to.
	 */
	void SetFromString(const FString& InValue) { Value = InValue; }

	/**
	 * Sets the held value to that of the given bool.
	 * @param InValue The bool to set the held value to.
	 */
	void SetFromBool(bool InValue) { Value = InValue; }

	/**
	 * Sets the held held array elements to that of the given int64 array. Clears any pre-existing elements.
	 * @param InValue The int64 array to set the held array elements to.
	 */
	void SetFromInt64Array(const TArray<int64>& InValue)
	{
		ArrayElements.Empty();
		for (auto& value : InValue)
		{
			UHLAValue* newValue = NewObject<UHLAValue>();
			newValue->SetFromInt64(value);
			ArrayElements.Add(newValue);
		}
	}

	/**
	 * Sets the held held array elements to that of the given double array. Clears any pre-existing elements.
	 * @param InValue The double array to set the held array elements to.
	 */
	void SetFromDoubleArray(const TArray<double>& InValue)
	{
		ArrayElements.Empty();
		for (auto& value : InValue)
		{
			UHLAValue* newValue = NewObject<UHLAValue>();
			newValue->SetFromDouble(value);
			ArrayElements.Add(newValue);
		}
	}

	/**
	 * Sets the held held array elements to that of the given uint64 array. Clears any pre-existing elements.
	 * @param InValue The uint64 array to set the held array elements to.
	 */
	void SetFromUInt64Array(const TArray<uint64>& InValue)
	{
		ArrayElements.Empty();
		for (auto& value : InValue)
		{
			UHLAValue* newValue = NewObject<UHLAValue>();
			newValue->SetFromUInt64(value);
			ArrayElements.Add(newValue);
		}
	}

	/**
	 * Sets the held held array elements to that of the given FString array. Clears any pre-existing elements.
	 * @param InValue The FString array to set the held array elements to.
	 */
	void SetFromStringArray(const TArray<FString>& InValue)
	{
		ArrayElements.Empty();
		for (auto& value : InValue)
		{
			UHLAValue* newValue = NewObject<UHLAValue>();
			newValue->SetFromString(value);
			ArrayElements.Add(newValue);
		}
	}

	/**
	 * Sets the held held array elements to that of the given bool array. Clears any pre-existing elements.
	 * @param InValue The bool array to set the held array elements to.
	 */
	void SetFromBoolArray(const TArray<bool>& InValue)
	{
		ArrayElements.Empty();
		for (auto& value : InValue)
		{
			UHLAValue* newValue = NewObject<UHLAValue>();
			newValue->SetFromBool(value);
			ArrayElements.Add(newValue);
		}
	}

	UPROPERTY(BlueprintReadWrite, Category = "GRILL SimBridge|HLA|HLA Value")
	TArray<TObjectPtr<UHLAValue>> ArrayElements;

	UPROPERTY(BlueprintReadWrite, Category = "GRILL SimBridge|HLA|HLA Value")
	TMap<FString, TObjectPtr<UHLAValue>> StructFields;

private:
	HLADataElementValue Value;
};
