// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLATypeRegistryDefs.h"
#include "HLAEnumsAndStructs.h"

#include <RTI/TypeDefs.h>

#include "HLAInteractionData.generated.h"

class UHLAObjectClassData;
class UHLARTISubsystem;
class HLATypeRegistry;
class HLAFomManager;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAInteractionData, Log, All);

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

	UFUNCTION(BlueprintCallable, Category = "HLA")
	void SetSingleParameter(const FHLAPropertyData& ParameterToSet);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	void SetParameters(const TArray<FHLAPropertyData>& ParametersToSet);

	UFUNCTION(BlueprintCallable, Category = "HLA")
	void Send();
	UFUNCTION(BlueprintCallable, Category = "HLA")
	void SendDirected(const UHLAObjectClassData* Target);

	TUniquePtr<rti1516_2025::InteractionClassHandle> HlaInteractionClassHandle;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString FomClassName;

	//Key = parameter name from FOM
	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	TMap<FString, TObjectPtr<UHLAValue>> Parameters;

	bool Sendable = false;

protected:
	virtual void PostDecode() {};

private:
	rti1516_2025::ParameterHandleValueMap EncodeParameters();
	UHLARTISubsystem* GetRtiSubsystem();
	const HLAInteractionParameter* GetParameterData(const HLATypeRegistry& Registry, const FString& ParameterName);

	HLAFomManager* FomManager;

	TMap<FString, HLAInteractionParameter> KnownParameterData;

	TWeakObjectPtr<UHLARTISubsystem> RtiSubsystem;
};