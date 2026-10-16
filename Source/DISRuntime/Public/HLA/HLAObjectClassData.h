// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLAEnumsAndStructs.h"
#include "HLAMapHandleHashing.h"
#include "HLATypeRegistryDefs.h"

#include <RTI/TypeDefs.h>

#include "HLAObjectClassData.generated.h"

class UHLAInteractionData;
class UHLARTISubsystem;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAObjectClassData, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FHLAAttributeUpdated, const FString&, AttributeName, const FString&, AttributeDataType, UHLAValue*, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHLADirectedInteraction, UHLAInteractionData*, ReceivedDirectedInteraction);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHLAObjectUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHLAObjectRemoved);

UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLAObjectClassData : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Object Class Data|Event")
	FHLAAttributeUpdated OnAttributeUpdated;
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Object Class Data|Event")
	FHLAObjectUpdated OnObjectUpdated;
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Object Class Data|Event")
	FHLAObjectRemoved OnObjectRemoved;
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Object Class Data|Event")
	FHLADirectedInteraction OnReceivedDirectedInteraction;

	UFUNCTION(BlueprintCallable, Category = "HLA")
	UHLAValue* GetAttribute(const FString& AttributeName) const
	{
		if (const auto* Found = Attributes.Find(AttributeName))
		{
			return *Found;
		}
		return nullptr;
	};

	UFUNCTION(BlueprintCallable, Category = "HLA")
	void SetSingleAttribute(const FHLAPropertyData& AttributeToSet);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	void SetAttributes(const TArray<FHLAPropertyData>& AttributesToSet);

	void ProvideAttributeValueUpdates(const rti1516_2025::AttributeHandleSet& AttributesToUpdate);
	UFUNCTION(BlueprintCallable, Category = "HLA")
	void UpdateAttributeValues(const TArray<FHLAPropertyData>& AttributesToUpdate);

	TUniquePtr<rti1516_2025::ObjectClassHandle> HlaObjectClassHandle;
	TUniquePtr<rti1516_2025::ObjectInstanceHandle> HlaObjectInstanceHandle;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString FomClassName;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString ObjectInstanceName;

	//Key = attribute name from FOM
	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	TMap<FString, TObjectPtr<UHLAValue>> Attributes;

	TMap<FString, rti1516_2025::AttributeHandle> AttributeNameToHandleMap;
	TMap<FString, HLAObjectAttribute> AttributeNameToDataMap;
	TMap<rti1516_2025::AttributeHandle, rti1516_2025::VariableLengthData> MostRecentAttributeValues;

	bool LocallyOwned = false;

protected:
	virtual void PostDecode() {};

private:
	UHLARTISubsystem* GetRtiSubsystem();

	TWeakObjectPtr<UHLARTISubsystem> RtiSubsystem;
};