// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLA/HLAEnumsAndStructs.h"
#include "UDPSubsystem.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "GameFramework/Info.h"

//Generated header
#include "SimBridgeGameManager.generated.h"

//Forward declarations
class UDISEntityManager;
class UHLARTISubsystem;
class UHLAFederateSubsystem;
class UDISClassEnumMappings;
class UHLASubscriptionMappings;

DECLARE_LOG_CATEGORY_EXTERN(LogSimBridgeGameManager, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDISExerciseIDUpdated, int32, NewExerciseID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDISSiteIDUpdated, int32, NewSiteID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDISApplicationIDUpdated, int32, NewApplicationID);

USTRUCT(Blueprintable)
struct FSendSocketInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Structs",
		Meta = (Tooltip = "The IP Address to send UDP packets to.\n\nIf Multicast is enabled, the IP Address should represent the Multicast Address. The valid Multicast Address range is 224.0.0.1 to 239.255.255.255"))
	FString IpAddress = "255.255.255.255";

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Structs",
		Meta = (Tooltip = "The Port to send UDP packets to. Valid Port ranges are from 1024 to 65535.", UIMin = 1024, UIMax = 65535, ClampMin = 1024, ClampMax = 65535))
	int32 Port = 3000;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Structs")
	FSendSocketSettings SocketSettings;
};

USTRUCT(Blueprintable)
struct FReceiveSocketInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Structs",
		Meta = (Tooltip = "The IP Address to receive UDP packets from. An IP Address of 0.0.0.0 listens to all connection on the specified port.\n\nIf Multicast is enabled, the IP Address should represent the Multicast Address. The valid Multicast Address range is 224.0.0.1 to 239.255.255.255"))
	FString IpAddress = "0.0.0.0";

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Structs",
		Meta = (Tooltip = "The Port to receive UDP packets from. Valid Port ranges are from 1024 to 65535.", UIMin = 1024, UIMax = 65535, ClampMin = 1024, ClampMax = 65535))
	int32 Port = 3000;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Structs")
	FReceiveSocketSettings SocketSettings;
};

UCLASS(Blueprintable)
class SIMBRIDGERUNTIME_API ASimBridgeGameManager : public AInfo
{
	GENERATED_BODY()

public:
	ASimBridgeGameManager();

	/**
	 * Called after the Exercise ID is updated through the associated setter.
	 * Passes the updated Exercise ID as a parameter.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL SimBridge|DIS|SimBridge Game Manager|Events")
	FDISExerciseIDUpdated OnDISExerciseIDUpdated;
	/**
	 * Called after the Site ID is updated through the associated setter.
	 * Passes the updated Site ID as a parameter.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL SimBridge|DIS|SimBridge Game Manager|Events")
	FDISSiteIDUpdated OnDISSiteIDUpdated;
	/**
	 * Called after the Application ID is updated through the associated setter.
	 * Passes the updated Application ID as a parameter.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL SimBridge|DIS|SimBridge Game Manager|Events")
	FDISApplicationIDUpdated OnDISApplicationIDUpdated;

	/**
	 * Gets a reference to the SimBridge Game Manager actor in the current open level.
	 * Returns the reference to the Game Manager if one is found. Returns null if nothing is found or if multiple exist in the level.
	 * @param WorldContextObject Object to get a world object pointer from.
	*/
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge", meta = (WorldContext = "WorldContextObject"))
	static ASimBridgeGameManager* GetSimBridgeGameManager(UObject* WorldContextObject);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS",
		Meta = (DisplayName = "DIS Enumeration Mapping", Tooltip = "The DIS Enumeration Mapping to use for this manager. This dictates the entity enumerations that will be recognized and managed by this DIS Game Manager."))
	UDISClassEnumMappings* DISEnumerationMappings;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|HLA",
		Meta = (DisplayName = "HLA Subscription Mapping", Tooltip = "The HLA Object Handle Mapping to use for this manager. This dictates the RTI object handles that will be recognized and managed by this DIS Game Manager."))
	UHLASubscriptionMappings* HLASubscriptionMappings;

	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|DIS|SimBridge Game Manager")
	int32 GetExerciseID();
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|DIS|SimBridge Game Manager")
	int32 GetSiteID();
	UFUNCTION(BlueprintPure, Category = "GRILL SimBridge|DIS|SimBridge Game Manager")
	int32 GetApplicationID();
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|SimBridge Game Manager")
	void SetExerciseID(int32 NewExerciseID);
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|SimBridge Game Manager")
	void SetSiteID(int32 NewSiteID);
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|DIS|SimBridge Game Manager")
	void SetApplicationID(int32 NewApplicationID);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	//Whether or not to auto connect receive sockets
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Networking")
	bool AutoConnectReceiveAddresses;
	//Receive sockets to auto setup
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Networking",
		meta = (DisplayName = "Auto Connect Receive Sockets", EditCondition = "AutoConnectReceiveAddresses"))
	TArray<FReceiveSocketInfo> ReceiveSocketsToSetup;
	//Whether or not to auto connect send sockets
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Networking")
	bool AutoConnectSendAddresses;
	//Send sockets to auto setup
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|DIS|Networking",
		meta = (DisplayName = "Auto Connect Send Sockets", EditCondition = "AutoConnectSendAddresses"))
	TArray<FSendSocketInfo> SendSocketsToSetup;

	//Whether or not to auto connect to an RTI
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|HLA|Networking")
	bool AutoConnectRTI;
	//Federation Execution to auto join
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|HLA|Networking",
		meta = (EditCondition = "AutoConnectRTI"))
	FFederationExecution FederationExecution;
	//RTI to auto connect to
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GRILL SimBridge|HLA|Networking",
		meta = (DisplayName = "RTI Configuration", EditCondition = "AutoConnectRTI"))
	FRtiConfiguration RtiConfiguration;

private:
	UFUNCTION()
	void HandleFederationExecutionUpdated(bool InFederationExecution, FString FederateNameUsed);

	void SetupDIS();

	UPROPERTY()
	TObjectPtr<UDISEntityManager> DisEntityManager;
	UPROPERTY()
	TObjectPtr<UHLARTISubsystem> HlaRtiSubsystem;
	UPROPERTY()
	TObjectPtr<UHLAFederateSubsystem> HlaFederateSubsystem;

	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|DIS",
		Meta = (DisplayName = "Exercise ID", Tooltip = "The Exercise ID of the DIS sim. Valid Exercise IDs range from 0 to 255.",
			UIMin = 0, UIMax = 255, ClampMin = 0, ClampMax = 255))
	int32 ExerciseID = 0;
	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|DIS",
		Meta = (DisplayName = "Site ID", Tooltip = "The Site ID of this application instance. Valid Site IDs range from 0 to 65535.",
			UIMin = 0, UIMax = 65535, ClampMin = 0, ClampMax = 65535))
	int32 SiteID = 0;
	UPROPERTY(EditAnywhere, Category = "GRILL SimBridge|DIS",
		Meta = (DisplayName = "Application ID", Tooltip = "The Application ID of this application instance. Valid Application IDs range from 0 to 65535.",
			UIMin = 0, UIMax = 65535, ClampMin = 0, ClampMax = 65535))
	int32 ApplicationID = 0;
};