// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project includes
#include "HLADataElementValue.h"

//Unreal Engine includes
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
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	bool AsBool() const { return CoerceBool(Value); };

	/**
	 * Returns the held value as a uint8
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	uint8 AsUInt8() const { return static_cast<uint8>(CoerceUInt(Value)); };

	/**
	 * Returns the held value as a uint64
	 */
	uint64 AsUInt64() const { return CoerceUInt(Value); }

	/**
	 * Returns the held value as an int32
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	int32 AsInt32() const { return static_cast<int32>(CoerceInt(Value)); };

	/**
	 * Returns the held value as an int32
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	int32 AsEnumValue() const
	{
		return AsInt32();
	}

	/**
	 * Returns the held value as an int64
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	int64 AsInt64() const { return CoerceInt(Value); };

	/**
	 * Returns the held value as a float
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	float AsFloat() const { return static_cast<float>(CoerceDouble(Value)); };

	/**
	 * Returns the held value as a double
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	double AsDouble() const { return CoerceDouble(Value); };

	/**
	 * Returns the held value as a string
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	FString AsString() const { return CoerceString(Value); };

	/**
	 * Returns the held value as a byte array
	 */
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|HLA Value")
	TArray<uint8> AsBytes() const
	{
		TArray<uint8> returnBytes;
		for (auto& element : ArrayElements)
		{
			returnBytes.Add(element->AsUInt8());
		}
		return returnBytes;
	}

	/// <summary>
	/// Sets the held value to that of the given HLADataElementValue.
	/// </summary>
	/// <param name="InValue">The HLADataElementValue to set the held value to.</param>
	void SetFromDataElementValue(HLADataElementValue InValue) { Value = InValue; }

	/// <summary>
	/// Sets the held value to that of the given uint64.
	/// </summary>
	/// <param name="InValue">The uint64 to set the held value to.</param>
	void SetFromUInt64(uint64_t InValue) { Value = InValue; }

	/// <summary>
	/// Sets the held value to that of the given int64.
	/// </summary>
	/// <param name="InValue">The int64 to set the held value to.</param>
	void SetFromInt64(int64_t InValue) { Value = InValue; }

	/// <summary>
	/// Sets the held value to that of the given double.
	/// </summary>
	/// <param name="InValue">The double to set the held value to.</param>
	void SetFromDouble(double InValue) { Value = InValue; }

	/// <summary>
	/// Sets the held value to that of the given FString.
	/// </summary>
	/// <param name="InValue">The FString to set the held value to.</param>
	void SetFromString(const FString& InValue) { Value = InValue; }

	/// <summary>
	/// Sets the held value to that of the given bool.
	/// </summary>
	/// <param name="InValue">The bool to set the held value to.</param>
	void SetFromBool(bool InValue) { Value = InValue; }

	/// <summary>
	/// Sets the held held array elements to that of the given int64 array. Clears any pre-existing elements.
	/// </summary>
	/// <param name="InValue">The int64 array to set the held array elements to.</param>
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

	/// <summary>
	/// Sets the held held array elements to that of the given double array. Clears any pre-existing elements.
	/// </summary>
	/// <param name="InValue">The double array to set the held array elements to.</param>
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

	/// <summary>
	/// Sets the held held array elements to that of the given uint64 array. Clears any pre-existing elements.
	/// </summary>
	/// <param name="InValue">The uint64 array to set the held array elements to.</param>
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

	/// <summary>
	/// Sets the held held array elements to that of the given FString array. Clears any pre-existing elements.
	/// </summary>
	/// <param name="InValue">The FString array to set the held array elements to.</param>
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

	/// <summary>
	/// Sets the held held array elements to that of the given bool array. Clears any pre-existing elements.
	/// </summary>
	/// <param name="InValue">The bool array to set the held array elements to.</param>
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

	UPROPERTY(BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Value")
	TArray<TObjectPtr<UHLAValue>> ArrayElements;

	UPROPERTY(BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Value")
	TMap<FString, TObjectPtr<UHLAValue>> StructFields;

private:
	HLADataElementValue Value;
};
