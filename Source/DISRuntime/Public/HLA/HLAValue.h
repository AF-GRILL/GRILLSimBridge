// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLADataElementValue.h"
#include "HLAValue.generated.h"

UCLASS(BlueprintType)
class DISRUNTIME_API UHLAValue : public UObject
{
	GENERATED_BODY()

public:

	HLADataElementValue AsRaw() const { return Value; };

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	bool AsBool() const { return CoerceBool(Value); };

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	uint8 AsUInt8() const { return static_cast<uint8>(CoerceUInt(Value)); };

	uint64 AsUInt64() const { return CoerceUInt(Value); }

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	int32 AsInt32() const { return static_cast<int32>(CoerceInt(Value)); };

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	int64 AsInt64() const { return CoerceInt(Value); };

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	float AsFloat() const { return static_cast<float>(CoerceDouble(Value)); };

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	double AsDouble() const { return CoerceDouble(Value); };

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	FString AsString() const { return CoerceString(Value); };

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	TArray<uint8> AsBytes() const
	{
		TArray<uint8> returnBytes;
		for (auto& element : ArrayElements)
		{
			returnBytes.Add(element->AsUInt8());
		}
		return returnBytes;
	}

	void SetFromDataElementValue(HLADataElementValue InValue) { Value = InValue; }

	void SetFromUInt64(uint64_t InValue) { Value = InValue; }

	void SetFromInt64(int64_t InValue) { Value = InValue; }

	void SetFromDouble(double InValue) { Value = InValue; }

	void SetFromString(const FString& InValue) { Value = InValue; }

	void SetFromBool(bool InValue) { Value = InValue; }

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

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	UHLAValue* GetField(const FString& FieldName, bool& bSuccess) const
	{
		UHLAValue* structField = nullptr;
		auto foundField = StructFields.Find(FieldName);
		if (foundField != nullptr && *foundField != nullptr)
		{
			structField = *foundField;
			bSuccess = true;
		}
		else
		{
			bSuccess = false;
		}

		return structField;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	TArray<FString> GetFieldNames() const
	{
		TArray<FString> keys;
		StructFields.GetKeys(keys);
		return keys;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	int32 AsEnumValue() const
	{
		return AsInt32();
	}

	UPROPERTY(BlueprintReadWrite, Category = "GRILL DIS|HLA|Value")
	TArray<UHLAValue*> ArrayElements;

	UPROPERTY(BlueprintReadWrite, Category = "GRILL DIS|HLA|Value")
	TMap<FString, UHLAValue*> StructFields;

private:
	HLADataElementValue Value;
};
