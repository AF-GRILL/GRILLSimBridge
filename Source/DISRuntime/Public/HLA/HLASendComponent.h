// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project includes
#include "HLAEnumsAndStructs.h"

//Unreal Engine includes
#include "Components/ActorComponent.h"
#include "CoreMinimal.h"

//Generated header
#include "HLASendComponent.generated.h"

//Forward declarations
class UHLARTISubsystem;
class UHLAFederateSubsystem;
class UHLAObjectData;
class HLAFomManager;

DECLARE_LOG_CATEGORY_EXTERN(LogHLASendComponent, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FFederationJoinedUpdated);

/**
 * The HLASendComponent handles basic sending HLA functionality.
 * It should be attached to actors where sending HLA is desired.
 */
UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "HLA Send Component"))
class DISRUNTIME_API UHLASendComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Send Component|Event")
	FFederationJoinedUpdated OnFederationJoined;

	// Sets default values for this component's properties
	UHLASendComponent();

	/// <summary>
	/// Blueprint passthrough for sending HLA Attribute updates.
	/// </summary>
	/// <param name="AttributesToUpdate">The attributes to send an update for.</param>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|HLA Send Component")
	void UpdateAttributeValues(TArray<FHLAPropertyData> AttributesToUpdate);

	/// <summary>
	/// Gets the HLA Object Instance Name represented by this send component.
	/// </summary>
	/// <returns>The HLA Object Instance Name.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|HLA Send Component")
	FString GetObjectInstanceName();

	/** The generated HLA Object class that is to represent this HLA Object. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Send Component|HLA Settings")
	TSubclassOf<UHLAObjectData> ObjectClass;
	/** The FOM attributes for this HLA Object that are to be publish. Example attribute types: Health, Marking, Spatial */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Send Component|HLA Settings")
	TArray<FString> AttributesToPublish;

	/** The object instance of the generated HLA Object class that represents this HLA Object */
	UPROPERTY()
	TObjectPtr<UHLAObjectData> HlaObjectData;

protected:
	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleFederateReadyChanged(bool FederateReady);

	UPROPERTY()
	TObjectPtr<UHLAFederateSubsystem> FederateSubsystem;
};
