// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"
#include "UObject/Interface.h"

//Generated header
#include "DISInterface.generated.h"

//Forward declarations
class UDISReceiveComponent;
class UDISSendComponent;

/**
 * 
 */
UINTERFACE(BlueprintType)
class SIMBRIDGERUNTIME_API UDISInterface : public UInterface
{
	GENERATED_BODY()
};

class SIMBRIDGERUNTIME_API IDISInterface 
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Interface")
		UDISReceiveComponent* GetActorDISReceiveComponent();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL SimBridge|DIS|DIS Interface")
		UDISSendComponent* GetActorDISSendComponent();
};