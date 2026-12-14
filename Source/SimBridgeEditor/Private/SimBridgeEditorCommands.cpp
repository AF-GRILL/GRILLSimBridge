// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "SimBridgeEditorCommands.h"

#define LOCTEXT_NAMESPACE "FSimBridgeEditorModule"

void FSimBridgeEditorCommands::RegisterCommands()
{
	UI_COMMAND(DISProjectSettings, "GRILL SimBridge", "Open the GRILL SimBridge plugin Project Settings", EUserInterfaceActionType::Button, FInputChord());
}

#undef LOCTEXT_NAMESPACE
