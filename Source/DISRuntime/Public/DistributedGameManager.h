// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLA/HLAEnumsAndStructs.h"
#include "GameFramework/Info.h"
#include "UDPSubsystem.h"
#include "DistributedGameManager.generated.h"

//Forward declarations
class UDISEntityManager;
class UHLARTISubsystem;
class UHLAFederateSubsystem;
class UDISClassEnumMappings;
class UHLASubscriptionMappings;

DECLARE_LOG_CATEGORY_EXTERN(LogDistributedGameManager, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDISSettingsUpdated, int32, NewExerciseID, int32, NewSiteID, int32, NewApplicationID);

USTRUCT(Blueprintable)
struct FSendSocketInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Structs",
		Meta = (Tooltip = "The IP Address to send UDP packets to.\n\nIf Multicast is enabled, the IP Address should represent the Multicast Address. The valid Multicast Address range is 224.0.0.1 to 239.255.255.255"))
	FString IpAddress = "255.255.255.255";

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Structs",
		Meta = (Tooltip = "The Port to send UDP packets to. Valid Port ranges are from 1024 to 65535.", UIMin = 1024, UIMax = 65535, ClampMin = 1024, ClampMax = 65535))
	int32 Port = 3000;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Structs")
	FSendSocketSettings SocketSettings;
};

USTRUCT(Blueprintable)
struct FReceiveSocketInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Structs",
		Meta = (Tooltip = "The IP Address to receive UDP packets from. An IP Address of 0.0.0.0 listens to all connection on the specified port.\n\nIf Multicast is enabled, the IP Address should represent the Multicast Address. The valid Multicast Address range is 224.0.0.1 to 239.255.255.255"))
	FString IpAddress = "0.0.0.0";

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Structs",
		Meta = (Tooltip = "The Port to receive UDP packets from. Valid Port ranges are from 1024 to 65535.", UIMin = 1024, UIMax = 65535, ClampMin = 1024, ClampMax = 65535))
	int32 Port = 3000;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Structs")
	FReceiveSocketSettings SocketSettings;
};

UCLASS(Blueprintable)
class DISRUNTIME_API ADistributedGameManager : public AInfo
{
	GENERATED_BODY()


public:
	ADistributedGameManager();

	/**
	 * Called after the Exercise ID, Site ID, or Application ID is updated through the associated setters.
	 * Passes the updated Exercise ID, Site ID, and Application ID as parameters.
	 */
	FDISSettingsUpdated OnDISSettingsUpdated;

	/**
	 * Gets a reference to the Distributed Game Manager actor in the current open level.
	 * Returns the reference to the Game Manager if one is found. Returns null if nothing is found or if multiple exist in the level.
	 * @param WorldContextObject Object to get a world object pointer from.
	*/
	UFUNCTION(BlueprintPure, Category = "GRILL DIS", meta = (WorldContext = "WorldContextObject"))
	static ADistributedGameManager* GetDistributedGameManager(UObject* WorldContextObject);

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GRILL DIS|DIS")
	bool DISEnabled;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS",
		Meta = (DisplayName = "DIS Enumeration Mapping", Tooltip = "The DIS Enumeration Mapping to use for this manager. This dictates the entity enumerations that will be recognized and managed by this DIS Game Manager.",
			EditCondition = "DISEnabled"))
	UDISClassEnumMappings* DISEnumerationMappings;
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GRILL DIS|HLA")
	bool HLAEnabled;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|HLA",
		Meta = (DisplayName = "HLA Subscription Mapping", Tooltip = "The HLA Object Handle Mapping to use for this manager. This dictates the RTI object handles that will be recognized and managed by this DIS Game Manager.",
			EditCondition = "HLAEnabled"))
	UHLASubscriptionMappings* HLASubscriptionMappings;

	UFUNCTION(BlueprintPure, Category = "GRILL DIS|DIS")
	int32 GetExerciseID();
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|DIS")
	int32 GetSiteID();
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|DIS")
	int32 GetApplicationID();
	void SetExerciseID(int32 NewExerciseID);
	void SetSiteID(int32 NewSiteID);
	void SetApplicationID(int32 NewApplicationID);

	/**
	 * Updates whether or not DIS is enabled and if DIS packets should be handled.
	 * If DIS is being disabled, all tracking maps will be cleared.
	 * If DIS is being enabled, all tracking maps will be setup and any auto connected settings will be followed.
	 * @param IsEnabled Whether or not DIS should be enabled.
	*/
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|DIS|Distributed Game Manager")
	void UpdateDISEnabled(bool IsEnabled);
	/**
	 * Updates whether or not HLA is enabled.
	 * If HLA is being disabled, the connected RTI will be disconnected from.
	 * If HLA is being enabled, all tracking maps will be setup and any auto connect settings will be followed.
	 * @param IsEnabled Whether or not HLA should be enabled.
	*/
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|DIS|Distributed Game Manager")
	void UpdateHLAEnabled(bool IsEnabled);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	//Whether or not to auto connect receive sockets
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Networking", meta = (EditCondition = "DISEnabled"))
	bool AutoConnectReceiveAddresses;
	//Receive sockets to auto setup
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Networking",
		meta = (DisplayName = "Auto Connect Receive Sockets", EditCondition = "AutoConnectReceiveAddresses && DISEnabled"))
	TArray<FReceiveSocketInfo> ReceiveSocketsToSetup;
	//Whether or not to auto connect send sockets
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Networking", meta = (EditCondition = "DISEnabled"))
	bool AutoConnectSendAddresses;
	//Send sockets to auto setup
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|DIS|Networking",
		meta = (DisplayName = "Auto Connect Send Sockets", EditCondition = "AutoConnectSendAddresses && DISEnabled"))
	TArray<FSendSocketInfo> SendSocketsToSetup;

	//Whether or not to auto connect to an RTI
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|HLA|Networking", meta = (EditCondition = "HLAEnabled"))
	bool AutoConnectRTI;
	//Federation Execution to auto join
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|HLA|Networking",
		meta = (EditCondition = "AutoConnectRTI && HLAEnabled"))
	FFederationExecution FederationExecution;
	//RTI to auto connect to
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL DIS|HLA|Networking",
		meta = (DisplayName = "RTI Configuration", EditCondition = "AutoConnectRTI && HLAEnabled"))
	FRtiConfiguration RtiConfiguration;

private:
	UFUNCTION()
	void HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed);

	UPROPERTY()
	TObjectPtr<UDISEntityManager> DisEntityManager;
	UPROPERTY()
	TObjectPtr<UHLARTISubsystem> HlaRtiSubsystem;
	UPROPERTY()
	TObjectPtr<UHLAFederateSubsystem> HlaFederateSubsystem;

	UPROPERTY(EditAnywhere, Category = "GRILL DIS|DIS",
		Meta = (DisplayName = "Exercise ID", Tooltip = "The Exercise ID of the DIS sim. Valid Exercise IDs range from 0 to 255.", EditCondition = "DISEnabled",
			UIMin = 0, UIMax = 255, ClampMin = 0, ClampMax = 255))
	int32 ExerciseID = 0;
	UPROPERTY(EditAnywhere, Category = "GRILL DIS|DIS",
		Meta = (DisplayName = "Site ID", Tooltip = "The Site ID of this application instance. Valid Site IDs range from 0 to 65535.", EditCondition = "DISEnabled",
			UIMin = 0, UIMax = 65535, ClampMin = 0, ClampMax = 65535))
	int32 SiteID = 0;
	UPROPERTY(EditAnywhere, Category = "GRILL DIS|DIS",
		Meta = (DisplayName = "Application ID", Tooltip = "The Application ID of this application instance. Valid Application IDs range from 0 to 65535.", EditCondition = "DISEnabled",
			UIMin = 0, UIMax = 65535, ClampMin = 0, ClampMax = 65535))
	int32 ApplicationID = 0;
};