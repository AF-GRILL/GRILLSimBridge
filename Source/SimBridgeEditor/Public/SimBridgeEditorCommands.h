// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "SimBridgeEditorStyle.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "Framework/Commands/Commands.h"

class FSimBridgeEditorCommands : public TCommands<FSimBridgeEditorCommands>
{
public:

	FSimBridgeEditorCommands()
		: TCommands<FSimBridgeEditorCommands>(TEXT("SimBridgeEditor"), NSLOCTEXT("Contexts", "SimBridgeEditor", "SimBridgeEditor Plugin"), NAME_None, FSimBridgeEditorStyle::GetStyleSetName())
	{
	}

	// TCommands<> interface
	virtual void RegisterCommands() override;

public:
	TSharedPtr< FUICommandInfo > DISProjectSettings;
};
