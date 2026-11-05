// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLASubscriptionMappingsFactory.h"

UHLASubscriptionMappingsFactory::UHLASubscriptionMappingsFactory()
{
	bCreateNew = true;
	bEditAfterNew = true;
	//Configure the class that this factory creates
	SupportedClass = UHLASubscriptionMappings::StaticClass();
}

UObject* UHLASubscriptionMappingsFactory::FactoryCreateNew(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	//Create the editor asset 
	UHLASubscriptionMappings* HLAObjectActorMappingsEditorAsset = NewObject<UHLASubscriptionMappings>(InParent, InClass, InName, Flags);
	return HLAObjectActorMappingsEditorAsset;
}
