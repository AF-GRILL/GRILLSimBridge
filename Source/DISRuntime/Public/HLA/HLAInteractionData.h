// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLAInteractionData.generated.h"

UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLAInteractionData : public UObject
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly, Category="HLA")
    FString InteractionClassName;

    //Key = parameter name from FOM
    UPROPERTY(BlueprintReadOnly, Category="HLA")
    TMap<FString, UHLAValue*> Parameters;

    virtual void PostDecode() {};

    UFUNCTION(BlueprintCallable, Category="HLA")
    UHLAValue* GetParameter(const FString& ParameterName) const
    {
        if (const auto* Found = Parameters.Find(ParameterName))
        {
            return *Found;
        }
        return nullptr;
    };
};