// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLAInteractionData.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FHLAParameterUpdated, const FString&, ParameterName, const FString&, ParameterDataType, UHLAValue*, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHLAInteractionUpdated);

namespace rti1516_2025
{
	class InteractionClassHandle;
}

UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLAInteractionData : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Interaction Data|Event")
	FHLAParameterUpdated OnParameterUpdated;
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Interaction Data|Event")
	FHLAInteractionUpdated OnInteractionUpdated;

	UFUNCTION(BlueprintCallable, Category = "HLA")
	UHLAValue* GetParameter(const FString& ParameterName) const
	{
		if (const auto* Found = Parameters.Find(ParameterName))
		{
			return *Found;
		}
		return nullptr;
	};

	void SetParameter(const FString& ParameterName, const FString& ParameterDataType, UHLAValue* Value)
	{
		Parameters.Add(ParameterName, Value);
		OnParameterUpdated.Broadcast(ParameterName, ParameterDataType, Value);
	}

	void FinishUpdate()
	{
		PostDecode();
		OnInteractionUpdated.Broadcast();
	}

	TUniquePtr<rti1516_2025::InteractionClassHandle> HlaInteractionClassHandle;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString FomClassName;

	//Key = parameter name from FOM
	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	TMap<FString, TObjectPtr<UHLAValue>> Parameters;

protected:
	virtual void PostDecode() {};

private:
};