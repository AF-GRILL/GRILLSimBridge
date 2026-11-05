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
class DISRUNTIME_API UDISInterface : public UInterface
{
	GENERATED_BODY()
};

class DISRUNTIME_API IDISInterface 
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS|DIS|DIS Interface")
		UDISReceiveComponent* GetActorDISReceiveComponent();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS|DIS|DIS Interface")
		UDISSendComponent* GetActorDISSendComponent();
};