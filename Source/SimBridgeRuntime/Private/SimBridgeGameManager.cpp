// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "SimBridgeGameManager.h"

//Project headers
#include "DIS/DISEntityManager.h"
#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLARTISubsystem.h"

//Unreal Engine headers
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(LogSimBridgeGameManager);

ASimBridgeGameManager::ASimBridgeGameManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

ASimBridgeGameManager* ASimBridgeGameManager::GetSimBridgeGameManager(UObject* WorldContextObject)
{
	ASimBridgeGameManager* Actor = nullptr;

	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		TArray<AActor*> Actors;
		UGameplayStatics::GetAllActorsOfClass(Cast<UObject>(World), ASimBridgeGameManager::StaticClass(), Actors);
		int NbActors = Actors.Num();
		if (NbActors == 0)
		{
			UE_LOG(LogSimBridgeGameManager, Error, TEXT("SimBridgeGameManager actor not found. Please add one to your world to configure your SimBridge Game Manager."));
		}
		else if (NbActors > 1)
		{
			UE_LOG(LogSimBridgeGameManager, Error, TEXT("Multiple SimBridgeGameManager actors found. Only one actor should be used to configure your SimBridge Game Manager."));
		}
		else
		{
			Actor = Cast<ASimBridgeGameManager>(Actors[0]);
		}
	}

	return Actor;
}

// Called when the game starts
void ASimBridgeGameManager::BeginPlay()
{
	Super::BeginPlay();

	DisEntityManager = GetWorld()->GetSubsystem<UDISEntityManager>();
	HlaRtiSubsystem = GetGameInstance()->GetSubsystem<UHLARTISubsystem>();
	HlaFederateSubsystem = GetWorld()->GetSubsystem<UHLAFederateSubsystem>();

	SetupDIS();

	if (AutoConnectRTI)
	{
		HlaRtiSubsystem->OnFederationExecutionUpdated.AddDynamic(this, &ASimBridgeGameManager::HandleFederationExecutionUpdated);
		HlaRtiSubsystem->ConnectRtiAndJoinFederationExecution(RtiConfiguration, FederationExecution);
	}
}

void ASimBridgeGameManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DisEntityManager)
	{
		DisEntityManager->Tick(DeltaTime);
	}

	if (HlaRtiSubsystem && HlaRtiSubsystem->IsFederationExecutionValid())
	{
		HlaFederateSubsystem->Tick(DeltaTime);
	}
}

void ASimBridgeGameManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (HlaRtiSubsystem)
	{
		HlaRtiSubsystem->OnFederationExecutionUpdated.RemoveDynamic(this, &ASimBridgeGameManager::HandleFederationExecutionUpdated);
	}
}

void ASimBridgeGameManager::HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed)
{
	if (InFederationExecution)
	{
		FederationExecution.FederateName = FederateNameUsed;
	}
}

void ASimBridgeGameManager::SetupDIS()
{
	UUDPSubsystem* udpProcessor = GetGameInstance()->GetSubsystem<UUDPSubsystem>();

	//Auto connect sockets if needed
	if (AutoConnectReceiveAddresses)
	{
		for (const FReceiveSocketInfo& socket : ReceiveSocketsToSetup)
		{
			if (!udpProcessor->CheckReceiveSocketConnected(socket.IpAddress, socket.Port))
			{
				int SocketID;
				udpProcessor->OpenReceiveSocket(socket.SocketSettings, SocketID, socket.IpAddress, socket.Port);
			}
		}
	}
	if (AutoConnectSendAddresses)
	{
		for (const FSendSocketInfo& socket : SendSocketsToSetup)
		{
			if (!udpProcessor->CheckSendSocketConnected(socket.IpAddress, socket.Port))
			{
				int SocketID;
				udpProcessor->OpenSendSocket(socket.SocketSettings, SocketID, socket.IpAddress, socket.Port);
			}
		}
	}
}

int32 ASimBridgeGameManager::GetExerciseID()
{
	return ExerciseID;
}

int32 ASimBridgeGameManager::GetSiteID()
{
	return SiteID;
}

int32 ASimBridgeGameManager::GetApplicationID()
{
	return ApplicationID;
}

void ASimBridgeGameManager::SetExerciseID(int32 NewExerciseID)
{
	ExerciseID = NewExerciseID;
	OnDISExerciseIDUpdated.Broadcast(ExerciseID);
}

void ASimBridgeGameManager::SetSiteID(int32 NewSiteID)
{
	SiteID = NewSiteID;
	OnDISSiteIDUpdated.Broadcast(SiteID);
}

void ASimBridgeGameManager::SetApplicationID(int32 NewApplicationID)
{
	ApplicationID = NewApplicationID;
	OnDISApplicationIDUpdated.Broadcast(ApplicationID);
}
