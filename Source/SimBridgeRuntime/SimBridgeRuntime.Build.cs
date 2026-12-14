// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

using EpicGames.Core;
using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using UnrealBuildTool;

public class SimBridgeRuntime : ModuleRules
{
    private string ThirdPartyPath
    {
        get { return Path.GetFullPath(Path.Combine(ModuleDirectory, "../ThirdParty/")); }
    }

    public SimBridgeRuntime(ReadOnlyTargetRules Target) : base(Target)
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

        //Add libraries to linker for use in C++ code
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

        //Include paths for usage in #include statements
        PublicIncludePaths.AddRange(
            new string[]
            {
                Path.Combine(ThirdPartyPath, "include"),
                Path.Combine(ModuleDirectory, "Public"),
                Path.Combine(ModuleDirectory, "Generated")
            });

        //Don't load the DLLs until their first call in code. This gives the StartupModule in SimBridgeRuntime time to get the DLL Handle
        PublicDelayLoadDLLs.AddRange(
            new string[]
            {
                "OpenDIS6.dll",
                "HLAShim.dll",
                "librti1516_2025vc143.dll",
                "libfedtime1516_2025vc143.dll"
            });

        //Mark DLLs to be included in packaged builds
        RuntimeDependencies.Add(Path.Combine(DisPath, "OpenDIS6.dll"));
        RuntimeDependencies.Add(Path.Combine(HlaPath, "HLAShim.dll"));
        RuntimeDependencies.Add(Path.Combine(HlaPath, "libprotobuf.dll"));
        RuntimeDependencies.Add(Path.Combine(HlaPath, "librti1516_2025vc143.dll"));
        RuntimeDependencies.Add(Path.Combine(HlaPath, "libfedtime1516_2025vc143.dll"));

        StageFomFiles(Target);
    }

    private void StageFomFiles(ReadOnlyTargetRules Target)
    {
        if (Target.Type == TargetType.Editor) { return; }
        if (Target.ProjectFile == null) { return; }

        DirectoryReference ProjectDir = Target.ProjectFile.Directory;
        ConfigHierarchy Ini = ConfigCache.ReadHierarchy(ConfigHierarchyType.Game, ProjectDir, Target.Platform);

        List<string> Entries;
        if (!Ini.GetArray("/Script/SimBridgeRuntime.SimBridgePluginSettings", "FOMFilePaths", out Entries)) { return; }

        int Index = 0;
        foreach (string Entry in Entries)
        {
            //Each entry looks like: (FilePath="C:/Users/me/Desktop/Base.xml")
            Match M = Regex.Match(Entry, "FilePath=\"(?<p>[^\"]*)\"");
            if (!M.Success || M.Groups["p"].Value.Length == 0) { continue; }

            //Paths are relative to the project dir
            string Source = Path.GetFullPath(Path.Combine(ProjectDir.FullName, M.Groups["p"].Value));
            if (!File.Exists(Source))
            {
                throw new BuildException("SimBridgeRuntime: FOM file not found for staging: " + Source);
            }

            string Dest = string.Format("$(ProjectDir)/Content/FOMXMLs/{0:D2}_{1}", Index++, Path.GetFileName(Source));
            RuntimeDependencies.Add(Dest, Source, StagedFileType.NonUFS);
        }
    }
}
