// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAComponent.h"
#include "HLAEnumsAndStructs.h"

//Unreal Engine headers
#include "Components/ActorComponent.h"
#include "CoreMinimal.h"

//Generated header
#include "HLAReceiveComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogHLAReceiveComponent, Log, All);

/**
 * The HLAReceiveComponent handles basic receiving HLA functionality.
 * It should be attached to actors where receiving HLA is desired.
 */
UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "HLA Receive Component"))
class DISRUNTIME_API UHLAReceiveComponent : public UHLAComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UHLAReceiveComponent();

	virtual void InitializeComponent() override;

protected:
	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/**
	 * Destroys the actor owning this component.
	 */
	UFUNCTION()
	void HandleObjectRemoved();
};
