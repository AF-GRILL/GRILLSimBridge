// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLAEnumsAndStructs.h"
#include "HLASimElementData.generated.h"

class UHLARTISubsystem;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAData, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHLAPropertyUpdated, const FHLAPropertyDataWithDataType&, PropertyName);

UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLASimElementData : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Interaction Data|Event")
	FHLAPropertyUpdated OnPropertyUpdated;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString FomClassName;

	void PostDecode(const TArray<FHLAPropertyDataWithDataType>& DataToDecode);

protected:
	void AssignValueToProperty(FProperty* Property, void* TargetMemory, UHLAValue* HLAValue);
	UHLARTISubsystem* GetRtiSubsystem();

	TWeakObjectPtr<UHLARTISubsystem> RtiSubsystem;
	TMap<FString, FProperty*> PropertyCache;
};