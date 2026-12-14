// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

//Project headers
#include "HLAEnumsAndStructs.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"

//Generated header
#include "HLAConnectRTIAsyncActions.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FConnectRTIResultPin);

/**
 *
 */
UCLASS()
class SIMBRIDGERUNTIME_API UHLAConnectRTIAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FConnectRTIResultPin OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FConnectRTIResultPin OnFailure;

	/**
	 * A blueprint friendly way to asynchronously connect to an RTI.
	 * @param WorldContextObject Object used to find the world. Supplied automatically in Blueprints.
	 * @param Configuration The RTI configuration settings.
	 * @return The async action object that drives the operation.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|HLA|RTI Async", meta = (BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject", DisplayName = "Connect RTI"))
	static UHLAConnectRTIAsyncAction* ConnectRTIAsync(UObject* WorldContextObject, FRtiConfiguration Configuration);

	virtual void Activate() override;

private:
	UPROPERTY()
	TObjectPtr<UObject> WorldContextObject;

	FRtiConfiguration Configuration;
};

/**
 *
 */
UCLASS()
class SIMBRIDGERUNTIME_API UHLAConnectRTIAndJoinAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FConnectRTIResultPin OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FConnectRTIResultPin OnFailure;

	/**
	 * A blueprint friendly way to asynchronously connect to an RTI and join a federation execution.
	 * @param WorldContextObject Object used to find the world. Supplied automatically in Blueprints.
	 * @param Configuration The RTI configuration settings.
	 * @param FedExecution The configuration info for the federation execution to create and join.
	 * @return The async action object that drives the operation.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|HLA|RTI Async", meta = (BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject", DisplayName = "Connect RTI And Join Federation Execution"))
	static UHLAConnectRTIAndJoinAsyncAction* ConnectRTIAndJoinAsync(UObject* WorldContextObject, FRtiConfiguration Configuration, FFederationExecution FedExecution);

	virtual void Activate() override;

private:
	UPROPERTY()
	TObjectPtr<UObject> WorldContextObject;

	FRtiConfiguration Configuration;
	FFederationExecution FedExecution;
};
