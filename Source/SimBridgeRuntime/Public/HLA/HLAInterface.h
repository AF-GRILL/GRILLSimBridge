// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"
#include "UObject/Interface.h"

//Generated header
#include "HLAInterface.generated.h"

//Forward declarations
class UHLAReceiveComponent;
class UHLASendComponent;

/**
 * 
 */
UINTERFACE(BlueprintType)
class SIMBRIDGERUNTIME_API UHLAInterface : public UInterface
{
	GENERATED_BODY()
};

class SIMBRIDGERUNTIME_API IHLAInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL SimBridge|HLA|HLA Interface")
		UHLAReceiveComponent* GetActorHLAReceiveComponent();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL SimBridge|HLA|HLA Interface")
		UHLASendComponent* GetActorHLASendComponent();
};