// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAComponent.h"

//Project headers
#include "HLA/HLAObjectData.h"

//Unreal Engine headers
#include "Engine/World.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY(LogHLAComponent);

// Sets default values for this component's properties
UHLAComponent::UHLAComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UHLAObjectData* UHLAComponent::GetHLAObjectData()
{
	return HlaObjectData;
}
