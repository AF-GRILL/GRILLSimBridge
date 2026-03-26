// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HLASendComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogHLASendComponent, Log, All);

//Forward declarations
class UHLARTISubsystem;
namespace rti1516_2025
{
	class ObjectInstanceHandle;
}

/**
 * The HLASendComponent handles basic sending HLA functionality.
 * It should be attached to actors where sending HLA is desired.
 */
UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "HLA Send Component"))
class DISRUNTIME_API UHLASendComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHLASendComponent();

	/**
	 * The name of the class of this component's actor in the RTI.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Send Component|HLA Settings")
	FString RtiObjectClassName;

	rti1516_2025::ObjectInstanceHandle* HlaObjectInstanceHandle;

protected:
	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UHLARTISubsystem* RtiSubsystem;
	bool Initialized = false;
};
