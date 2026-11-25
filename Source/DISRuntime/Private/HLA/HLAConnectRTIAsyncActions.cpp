// Fill out your copyright notice in the Description page of Project Settings.

//Header file
#include "HLA/HLAConnectRTIAsyncActions.h"

//Project headers
#include "HLA/HLARTISubsystem.h"

//Unreal Engine headers
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UHLAConnectRTIAsyncAction* UHLAConnectRTIAsyncAction::ConnectRTIAsync(UObject* InWorldContextObject, FRtiConfiguration InConfiguration)
{
	UHLAConnectRTIAsyncAction* Action = NewObject<UHLAConnectRTIAsyncAction>();
	Action->WorldContextObject = InWorldContextObject;
	Action->Configuration = InConfiguration;
	Action->RegisterWithGameInstance(InWorldContextObject);
	return Action;
}

void UHLAConnectRTIAsyncAction::Activate()
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UHLARTISubsystem* Subsystem = GI ? GI->GetSubsystem<UHLARTISubsystem>() : nullptr;

	if (!Subsystem)
	{
		OnFailure.Broadcast();
		SetReadyToDestroy();
		return;
	}

	TWeakObjectPtr<UHLAConnectRTIAsyncAction> WeakThis(this);

	Subsystem->ConnectRTI(Configuration.GetConfiguration())
		.Next([WeakThis](bool bConnected)
			{
				if (UHLAConnectRTIAsyncAction* This = WeakThis.Get())
				{
					(bConnected ? This->OnSuccess : This->OnFailure).Broadcast();
					This->SetReadyToDestroy();
				}
			});
}

UHLAConnectRTIAndJoinAsyncAction* UHLAConnectRTIAndJoinAsyncAction::ConnectRTIAndJoinAsync(UObject* InWorldContextObject, FRtiConfiguration InConfiguration, FFederationExecution InFedExecution)
{
	UHLAConnectRTIAndJoinAsyncAction* Action = NewObject<UHLAConnectRTIAndJoinAsyncAction>();
	Action->WorldContextObject = InWorldContextObject;
	Action->Configuration = InConfiguration;
	Action->FedExecution = InFedExecution;
	Action->RegisterWithGameInstance(InWorldContextObject);
	return Action;
}

void UHLAConnectRTIAndJoinAsyncAction::Activate()
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UHLARTISubsystem* Subsystem = GI ? GI->GetSubsystem<UHLARTISubsystem>() : nullptr;

	if (!Subsystem)
	{
		OnFailure.Broadcast();
		SetReadyToDestroy();
		return;
	}

	TWeakObjectPtr<UHLAConnectRTIAndJoinAsyncAction> WeakThis(this);

	Subsystem->ConnectRtiAndJoinFederationExecution(Configuration, FedExecution)
		.Next([WeakThis](bool bSuccess)
			{
				if (UHLAConnectRTIAndJoinAsyncAction* This = WeakThis.Get())
				{
					(bSuccess ? This->OnSuccess : This->OnFailure).Broadcast();
					This->SetReadyToDestroy();
				}
			});
}