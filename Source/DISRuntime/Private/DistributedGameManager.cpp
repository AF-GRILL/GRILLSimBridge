// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "DistributedGameManager.h"

//Project headers
#include "DIS/DISEntityManager.h"
#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLARTISubsystem.h"

//Unreal Engine headers
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(LogDistributedGameManager);

ADistributedGameManager::ADistributedGameManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

ADistributedGameManager* ADistributedGameManager::GetDistributedGameManager(UObject* WorldContextObject)
{
	ADistributedGameManager* Actor = nullptr;

	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		TArray<AActor*> Actors;
		UGameplayStatics::GetAllActorsOfClass(Cast<UObject>(World), ADistributedGameManager::StaticClass(), Actors);
		int NbActors = Actors.Num();
		if (NbActors == 0)
		{
			UE_LOG(LogDistributedGameManager, Error, TEXT("DistributedGameManager actor not found. Please add one to your world to configure your Distributed Game Manager."));
		}
		else if (NbActors > 1)
		{
			UE_LOG(LogDistributedGameManager, Error, TEXT("Multiple DistributedGameManager actors found. Only one actor should be used to configure your Distributed Game Manager."));
		}
		else
		{
			Actor = Cast<ADistributedGameManager>(Actors[0]);
		}
	}

	return Actor;
}

// Called when the game starts
void ADistributedGameManager::BeginPlay()
{
	Super::BeginPlay();

	DisEntityManager = GetWorld()->GetSubsystem<UDISEntityManager>();
	HlaRtiSubsystem = GetGameInstance()->GetSubsystem<UHLARTISubsystem>();
	HlaFederateSubsystem = GetWorld()->GetSubsystem<UHLAFederateSubsystem>();

	SetupDIS();

	if (AutoConnectRTI)
	{
		HlaRtiSubsystem->OnFederationExecutionUpdated.AddDynamic(this, &ADistributedGameManager::HandleFederationExecutionUpdated);
		HlaRtiSubsystem->ConnectRtiAndJoinFederationExecution(RtiConfiguration, FederationExecution);
	}
}

void ADistributedGameManager::Tick(float DeltaTime)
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

void ADistributedGameManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (HlaRtiSubsystem)
	{
		HlaRtiSubsystem->OnFederationExecutionUpdated.RemoveDynamic(this, &ADistributedGameManager::HandleFederationExecutionUpdated);
	}
}

void ADistributedGameManager::HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed)
{
	if (InFederationExecution)
	{
		FederationExecution.FederateName = FederateNameUsed;
	}
}

void ADistributedGameManager::SetupDIS()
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

int32 ADistributedGameManager::GetExerciseID()
{
	return ExerciseID;
}

int32 ADistributedGameManager::GetSiteID()
{
	return SiteID;
}

int32 ADistributedGameManager::GetApplicationID()
{
	return ApplicationID;
}

void ADistributedGameManager::SetExerciseID(int32 NewExerciseID)
{
	ExerciseID = NewExerciseID;
	OnDISSettingsUpdated.Broadcast(ExerciseID, SiteID, ApplicationID);
}

void ADistributedGameManager::SetSiteID(int32 NewSiteID)
{
	SiteID = NewSiteID;
	OnDISSettingsUpdated.Broadcast(ExerciseID, SiteID, ApplicationID);
}

void ADistributedGameManager::SetApplicationID(int32 NewApplicationID)
{
	ApplicationID = NewApplicationID;
	OnDISSettingsUpdated.Broadcast(ExerciseID, SiteID, ApplicationID);
}
