// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

class FToolBarBuilder;
class FMenuBuilder;

class FDISEditorModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
