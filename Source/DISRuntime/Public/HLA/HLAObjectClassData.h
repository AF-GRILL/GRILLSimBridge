// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLASimElementData.h"
#include "HLAEnumsAndStructs.h"
#include "HLAMapHandleHashing.h"
#include "HLATypeRegistryDefs.h"

#include <RTI/TypeDefs.h>

#include "HLAObjectClassData.generated.h"

class UHLAInteractionClassData;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAObjectClassData, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHLADirectedInteraction, UHLAInteractionClassData*, ReceivedDirectedInteraction);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHLAObjectRemoved);

UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLAObjectClassData : public UHLASimElementData
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Object Class Data|Event")
	FHLAObjectRemoved OnObjectRemoved;
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Object Class Data|Event")
	FHLADirectedInteraction OnReceivedDirectedInteraction;

	void ProvideAttributeValueUpdates(const rti1516_2025::AttributeHandleSet& AttributesToUpdate);
	UFUNCTION(BlueprintCallable, Category = "HLA")
	void UpdateAttributeValues(const TArray<FHLAPropertyData>& AttributesToUpdate);

	TUniquePtr<rti1516_2025::ObjectClassHandle> HlaObjectClassHandle;
	TUniquePtr<rti1516_2025::ObjectInstanceHandle> HlaObjectInstanceHandle;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString ObjectInstanceName;

	TMap<FString, rti1516_2025::AttributeHandle> AttributeNameToHandleMap;
	TMap<FString, HLAObjectAttribute> AttributeNameToDataMap;
	TMap<rti1516_2025::AttributeHandle, rti1516_2025::VariableLengthData> MostRecentAttributeValues;

	bool LocallyOwned = false;
};