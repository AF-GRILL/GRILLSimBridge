// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.generated.h"

UCLASS(BlueprintType)
class DISRUNTIME_API UHLAValue : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	bool AsBool() const
	{
		return NumericValue != 0;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	uint8 AsUInt8() const
	{
		return NumericValue;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	int32 AsInt32() const
	{
		return NumericValue;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	int64 AsInt64() const
	{
		return NumericValue;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	float AsFloat() const
	{
		return NumericValue;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	double AsDouble() const
	{
		return NumericValue;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	FString AsString() const
	{
		return StringValue;
	};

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
	FString AsEnumName() const
	{
		return EnumTypeName;
	};

	UFUNCTION(BlueprintPure, Category = "HLA|Value")
	int32 AsEnumValue() const
	{
		return AsInt32();
	}

	double NumericValue = 0.0;
	FString StringValue;

	UPROPERTY()
	TArray<UHLAValue*> ArrayElements;

	UPROPERTY()
	TMap<FString, UHLAValue*> StructFields;

	UPROPERTY()
	FString EnumTypeName;
};
