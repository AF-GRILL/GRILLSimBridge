// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "DistributedGameManager.h"
#include "Kismet/GameplayStatics.h"
#include "DIS/DIS_BPFL.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "HLA/HLAFederateSubsystem.h"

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
			UE_LOG(LogDistributedGameManager, Error, TEXT("DistributedGameManager actor not found. Please add one to your world to configure your DIS Game Manager."));
		}
		else if (NbActors > 1)
		{
			UE_LOG(LogDistributedGameManager, Error, TEXT("Multiple DistributedGameManager actors found. Only one actor should be used to configure your DIS Game Manager."));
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

	UUDPSubsystem *udpProcessor = GetGameInstance()->GetSubsystem<UUDPSubsystem>();

	//Auto connect sockets if needed
	if (AutoConnectReceiveAddresses) 
	{
		for (const FReceiveSocketInfo& socket : ReceiveSocketsToSetup)
		{
			int SocketID;
			udpProcessor->OpenReceiveSocket(socket.SocketSettings, SocketID, socket.IpAddress, socket.Port);
		}
	}
	if (AutoConnectSendAddresses)
	{
		for (const FSendSocketInfo& socket : SendSocketsToSetup)
		{
			int SocketID;
			udpProcessor->OpenSendSocket(socket.SocketSettings, SocketID, socket.IpAddress, socket.Port);
		}
	}

	DisEntityManager = GetWorld()->GetSubsystem<UDISEntityManager>();
	DisEntityManager->Setup(this);

	if (HLAObjectHandles)
	{
		UHLARTISubsystem* rtiSubsystem = GetGameInstance()->GetSubsystem<UHLARTISubsystem>();
		UHLAFederateSubsystem* fedSubsystem = GetGameInstance()->GetSubsystem<UHLAFederateSubsystem>();
		for (const FHLAObjectActorStruct& HLAMapping : HLAObjectHandles->HLAObjectActorArray)
		{
			try
			{
				//TODO: None of this should be performed until the RTI is connected to...
				rti1516_2025::ObjectClassHandle objectHandle = rtiSubsystem->GetObjectClassHandle(HLAMapping.RtiObjectClassName);
				fedSubsystem->AddObjectHandleActorMapping(objectHandle, HLAMapping.HLAObject);
			}
			catch (const rti1516_2025::Exception& ex) 
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("HLA Object Class Handle not initialized due to: %s"), *FString(ex.what().c_str()));
			}
		}
	}
}

void ADistributedGameManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	DisEntityManager->Tick(DeltaTime);
}