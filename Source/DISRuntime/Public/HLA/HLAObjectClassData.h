// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLAObjectClassData.generated.h"

UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLAObjectClassData : public UObject
{
	GENERATED_BODY()
public:

	UFUNCTION(BlueprintCallable, Category = "HLA")
	UHLAValue* GetAttribute(const FString& AttributeName) const
	{
		if (const auto* Found = Attributes.Find(AttributeName))
		{
			return *Found;
		}
		return nullptr;
	};

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString ObjectClassName;

	UPROPERTY(BlueprintReadOnly, Category = "HLA")
	FString ObjectInstanceName;

private:
	virtual void PostDecode() {};
	
	//Key = attribute name from FOM
	TMap<FString, UHLAValue*> Attributes;
};