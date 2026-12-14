// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

using UnrealBuildTool;

public class SimBridgeEditor : ModuleRules
{
	public SimBridgeEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "SimBridgeRuntime",
                "AssetTools"
				// ... add other public dependencies that you statically link with here ...
			}
            );


        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Projects",
                "InputCore",
                "UnrealEd",
                "ToolMenus",
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore",
                "PropertyEditor"
				// ... add private dependencies that you statically link with here ...	
			}
            );
    }
}
