// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class DISRuntime : ModuleRules
{
	private string ThirdPartyPath
    {
        get { return Path.GetFullPath(Path.Combine(ModuleDirectory, "../ThirdParty/")); }
    }
		
	public DISRuntime(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		bEnableExceptions = true;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"Sockets",
				"Networking",
				"GeoReferencing"
			}
			);			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Projects",
				"Slate",
				"CoreUObject",
				"Engine",
				"SlateCore"
			}
			);

        string BinaryPath = Path.Combine(ThirdPartyPath, "Binaries");
		string DisPath = Path.Combine(BinaryPath, "Win64/dis");
		string HlaPath = Path.Combine(BinaryPath, "Win64/hla");

        PublicAdditionalLibraries.Add(Path.Combine(BinaryPath, "Win64/pugixml.lib"));

        PublicSystemLibraryPaths.Add(DisPath);
        PublicSystemLibraryPaths.Add(HlaPath);
		
        PublicAdditionalLibraries.Add(Path.Combine(DisPath, "OpenDIS6.lib"));
        PublicAdditionalLibraries.Add(Path.Combine(HlaPath, "HLAShim.lib"));
        PublicAdditionalLibraries.Add(Path.Combine(HlaPath, "librti1516_2025vc143.lib"));
        PublicAdditionalLibraries.Add(Path.Combine(HlaPath, "libfedtime1516_2025vc143.lib"));
		
        PublicIncludePaths.Add(Path.Combine(ThirdPartyPath, "include"));
		
		PublicDelayLoadDLLs.Add("OpenDIS6.dll");
		PublicDelayLoadDLLs.Add("HLAShim.dll");
        PublicDelayLoadDLLs.Add("librti1516_2025vc143.dll");
		PublicDelayLoadDLLs.Add("libfedtime1516_2025vc143.dll");
		
		RuntimeDependencies.Add(Path.Combine(DisPath, "OpenDIS6.dll"));
		RuntimeDependencies.Add(Path.Combine(HlaPath, "HLAShim.dll"));
		RuntimeDependencies.Add(Path.Combine(HlaPath, "librti1516_2025vc143.dll"));
		RuntimeDependencies.Add(Path.Combine(HlaPath, "libfedtime1516_2025vc143.dll"));
    }
}
