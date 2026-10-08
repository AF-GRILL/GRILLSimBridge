// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include <RTI/TypeDefs.h>
#include "HLAObjectClassData.generated.h"

class UHLAInteractionData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FHLAAttributeUpdated, const FString&, AttributeName, const FString&, AttributeDataType, UHLAValue*, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHLADirectedInteraction, UHLAInteractionData*, ReceivedDirectedInteraction);
DECLARE_MULTICAST_DELEGATE_OneParam(FHLAProvideAttributeUpdates, const rti1516_2025::AttributeHandleSet&);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHLAObjectUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHLAObjectRemoved);

namespace rti1516_2025
{
	class ObjectClassHandle;
	class ObjectInstanceHandle;
}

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
	FHLAProvideAttributeUpdates OnProvideAttributeValueUpdate;

	UFUNCTION(BlueprintCallable, Category = "HLA")
	UHLAValue* GetAttribute(const FString& AttributeName) const
	{
		if (const auto* Found = Attributes.Find(AttributeName))
		{
			return *Found;
		}
		return nullptr;
	};

	void SetAttribute(const FString& AttributeName, const FString& AttributeDataType, UHLAValue* Value)
	{
		Attributes.Add(AttributeName, Value);
		OnAttributeUpdated.Broadcast(AttributeName, AttributeDataType, Value);
	}

	void FinishUpdate()
	{
		PostDecode();
		OnObjectUpdated.Broadcast();
	}

	TUniquePtr<rti1516_2025::ObjectClassHandle> HlaObjectClassHandle;
	TUniquePtr<rti1516_2025::ObjectInstanceHandle> HlaObjectInstanceHandle;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString FomClassName;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString ObjectInstanceName;

	//Key = attribute name from FOM
	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	TMap<FString, TObjectPtr<UHLAValue>> Attributes;

protected:
	virtual void PostDecode() {};

private:
};