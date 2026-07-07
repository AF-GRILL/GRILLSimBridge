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
                "GeoReferencing",
                "DeveloperSettings"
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

        PublicSystemLibraryPaths.AddRange(
            new string[]
            { 
                DisPath,
                HlaPath
            });

        PublicAdditionalLibraries.AddRange(
            new string[]
            {
                Path.Combine(DisPath, "OpenDIS6.lib"),
                Path.Combine(HlaPath, "HLAShim.lib"),
                Path.Combine(HlaPath, "librti1516_2025vc143.lib"),
                Path.Combine(HlaPath, "libfedtime1516_2025vc143.lib")
            });


        PublicIncludePaths.AddRange(
            new string[] 
            { 
                Path.Combine(ThirdPartyPath, "include"),
                Path.Combine(ModuleDirectory, "Public"),
                Path.Combine(ModuleDirectory, "Generated")
            });

        PublicDelayLoadDLLs.AddRange(
            new string[] 
            { 
                "OpenDIS6.dll",
                "HLAShim.dll",
                "librti1516_2025vc143.dll",
                "libfedtime1516_2025vc143.dll"
            });

        RuntimeDependencies.Add(Path.Combine(DisPath, "OpenDIS6.dll"));
        RuntimeDependencies.Add(Path.Combine(HlaPath, "HLAShim.dll"));
        RuntimeDependencies.Add(Path.Combine(HlaPath, "librti1516_2025vc143.dll"));
        RuntimeDependencies.Add(Path.Combine(HlaPath, "libfedtime1516_2025vc143.dll"));
    }
}
