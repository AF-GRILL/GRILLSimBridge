// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLAFederateAmbassador.h"

DEFINE_LOG_CATEGORY(LogFederateSubsystem);

void UHLAFederateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	FederateAmbassador = new UHLAFederateAmbassador(this);
	FomManager = new UHLAFomManager();
	//TODO: Load XML (or multiple XMLs) into Registry. Probably want this to be a project setting or something of the sorts for user to set it in the editor.
	FomManager->LoadFomXmlIntoRegistry("C:\\Users\\huggy\\Desktop\\RPR_FOM_v3.0_1516-2010.xml");
	if (FomManager->Registry)
	{
		Decoder = new UHLATypeDecoder(*FomManager->Registry);
	}
}

void UHLAFederateSubsystem::Deinitialize()
{
}

void UHLAFederateSubsystem::HandleAttributeUpdate()
{
}
