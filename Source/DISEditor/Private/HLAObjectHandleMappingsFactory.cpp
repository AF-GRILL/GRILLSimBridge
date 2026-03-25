// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.


#include "HLAObjectHandleMappingsFactory.h"


UHLAObjectHandleMappingsFactory::UHLAObjectHandleMappingsFactory()
{
	bCreateNew = true;
	bEditAfterNew = true;
	//Configure the class that this factory creates
	SupportedClass = UHLAObjectHandleMappings::StaticClass();
}

UObject* UHLAObjectHandleMappingsFactory::FactoryCreateNew(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	//Create the editor asset 
	UHLAObjectHandleMappings* HLAObjectActorMappingsEditorAsset = NewObject<UHLAObjectHandleMappings>(InParent, InClass, InName, Flags);
	return HLAObjectActorMappingsEditorAsset;
}
