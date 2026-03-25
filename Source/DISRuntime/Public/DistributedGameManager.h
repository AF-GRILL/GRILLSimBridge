// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DIS/EnumsAndStructs/DISEnumsAndStructs.h"
#include "DIS/PDUMasterInclude.h"
#include "DIS/DISClassEnumMappings.h"
#include "DIS/DISEntityManager.h"
#include "HLA/HLAObjectHandleMappings.h"
#include "UDPSubsystem.h"
#include "GameFramework/Info.h"
#include "DistributedGameManager.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogDistributedGameManager, Log, All);

USTRUCT(Blueprintable)
struct FSendSocketInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Structs",
		Meta = (Tooltip = "The IP Address to send UDP packets to.\n\nIf Multicast is enabled, the IP Address should represent the Multicast Address. The valid Multicast Address range is 224.0.0.1 to 239.255.255.255"))
		FString IpAddress = "255.255.255.255";

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Structs",
		Meta = (Tooltip = "The Port to send UDP packets to. Valid Port ranges are from 1024 to 65535.", UIMin = 1024, UIMax = 65535, ClampMin = 1024, ClampMax = 65535))
		int32 Port = 3000;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Structs")
		FSendSocketSettings SocketSettings;
};

USTRUCT(Blueprintable)
struct FReceiveSocketInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Structs",
		Meta = (Tooltip = "The IP Address to receive UDP packets from. An IP Address of 0.0.0.0 listens to all connection on the specified port.\n\nIf Multicast is enabled, the IP Address should represent the Multicast Address. The valid Multicast Address range is 224.0.0.1 to 239.255.255.255"))
		FString IpAddress = "0.0.0.0";

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Structs",
		Meta = (Tooltip = "The Port to receive UDP packets from. Valid Port ranges are from 1024 to 65535.", UIMin = 1024, UIMax = 65535, ClampMin = 1024, ClampMax = 65535))
		int32 Port = 3000;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Structs")
		FReceiveSocketSettings SocketSettings;
};

UCLASS(Blueprintable)
class DISRUNTIME_API ADistributedGameManager : public AInfo
{
	GENERATED_BODY()


public:
	ADistributedGameManager();

	/**
	 * Gets a reference to the DIS Game Manager actor in the current open level.
	 * Returns the reference to the Game Manager if one is found. Returns null if nothing is found or if multiple exist in the level.
	 * @param WorldContextObject Object to get a world object pointer from.
	*/
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|DIS|Game Manager", meta = (WorldContext = "WorldContextObject"))
		static ADistributedGameManager* GetDistributedGameManager(UObject* WorldContextObject);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager",
		Meta = (DisplayName = "DIS Enumeration Mapping", Tooltip = "The DIS Enumeration Mapping to use for this manager. This dictates the entity enumerations that will be recognized and managed by this DIS Game Manager."))
		UDISClassEnumMappings* DISClassEnum;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|HLA|Game Manager",
		Meta = (DisplayName = "HLA Object Handle Mapping", Tooltip = "The HLA Object Handle Mapping to use for this manager. This dictates the RTI object handles that will be recognized and managed by this DIS Game Manager."))
		UHLAObjectHandleMappings* HLAObjectHandles;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager",
		Meta = (DisplayName = "Exercise ID", Tooltip = "The Exercise ID of the DIS sim. Valid Exercise IDs range from 0 to 255.", UIMin = 0, UIMax = 255, ClampMin = 0, ClampMax = 255))
		int32 ExerciseID = 0;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager",
		Meta = (DisplayName = "Site ID", Tooltip = "The Site ID of this application instance. Valid Site IDs range from 0 to 65535.", UIMin = 0, UIMax = 65535, ClampMin = 0, ClampMax = 65535))
		int32 SiteID = 0;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager",
		Meta = (DisplayName = "Application ID", Tooltip = "The Application ID of this application instance. Valid Application IDs range from 0 to 65535.", UIMin = 0, UIMax = 65535, ClampMin = 0, ClampMax = 65535))
		int32 ApplicationID = 0;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	//Whether or not to auto connect receive sockets
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Networking")
		bool AutoConnectReceiveAddresses;
	//Receive sockets to auto setup
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Networking",
		meta = (DisplayName = "Auto Connect Receive Sockets", EditCondition = "AutoConnectReceiveAddresses"))
		TArray<FReceiveSocketInfo> ReceiveSocketsToSetup;
	//Whether or not to auto connect send sockets
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Networking")
		bool AutoConnectSendAddresses;
	//Send sockets to auto setup
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Game Manager|Networking",
		meta = (DisplayName = "Auto Connect Send Sockets", EditCondition = "AutoConnectSendAddresses"))
		TArray<FSendSocketInfo> SendSocketsToSetup;

private:
	UDISEntityManager* DisEntityManager;
};