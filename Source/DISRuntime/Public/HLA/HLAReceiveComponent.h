// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <memory>
#include <RTI/Typedefs.h>

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HLATypeRegistryDefs.h"
#include "HLATypeDecoderValues.h"
#include "HLAReceiveComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogHLAReceiveComponent, Log, All);

/**
 * The HLAReceiveComponent handles basic receiving HLA functionality.
 * It should be attached to actors where receiving HLA is desired.
 */
UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "HLA Receive Component"))
class DISRUNTIME_API UHLAReceiveComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHLAReceiveComponent();

	virtual void InitializeComponent() override;

	void HandleAttributeUpdate(rti1516_2025::AttributeHandle AttributeToUpdate, std::string AttributeName, TypeDecoder::HLADecodedValue DecodedValue);

	/**
	 * The name of the class of this component's actor in the RTI.
	 */
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GRILL DIS|HLA|HLA Receive Component|HLA Settings")
	FString RtiObjectClassName;*/

	rti1516_2025::ObjectInstanceHandle* HlaObjectInstanceHandle;

	/**
	 * Whether or not the associated entity was spawned by the network or not.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "GRILL DIS|DIS|DIS Receive Component|DIS Info")
	bool SpawnedFromNetwork = false;

protected:
	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
};
