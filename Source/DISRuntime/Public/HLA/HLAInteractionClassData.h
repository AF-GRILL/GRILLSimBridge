// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLASimElementData.h"
#include "HLAValue.h"
#include "HLATypeRegistryDefs.h"

#include <RTI/TypeDefs.h>

#include "HLAInteractionClassData.generated.h"

class UHLAObjectClassData;
class HLATypeRegistry;
class HLAFomManager;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAInteractionData, Log, All);

namespace rti1516_2025
{
	class InteractionClassHandle;
}

UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLAInteractionClassData : public UHLASimElementData
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "HLA")
	void Send();
	UFUNCTION(BlueprintCallable, Category = "HLA")
	void SendDirected(const UHLAObjectClassData* Target);

	TUniquePtr<rti1516_2025::InteractionClassHandle> HlaInteractionClassHandle;

protected:
	virtual rti1516_2025::ParameterHandleValueMap EncodeParameters() { return rti1516_2025::ParameterHandleValueMap(); };
	void EncodeParameterIntoValueMap(const FString& ParameterName, const UHLAValue* ParameterData, rti1516_2025::ParameterHandleValueMap& ParameterMap);

private:
	const HLAInteractionParameter* GetParameterData(const HLATypeRegistry& Registry, const FString& ParameterName);

	HLAFomManager* FomManager;
	TMap<FString, HLAInteractionParameter> KnownParameterData;
};