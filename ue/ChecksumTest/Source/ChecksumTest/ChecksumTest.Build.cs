using UnrealBuildTool;
using System.IO;

public class ChecksumTest : ModuleRules
{
    public ChecksumTest(ReadOnlyTargetRules Target) : base(Target)

    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        bEnableExceptions = true;


        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput"
        });

        PrivateDependencyModuleNames.AddRange(new string[] { });

        // -------------------------
        // YOUR LOCAL LIB
        // -------------------------
        PublicIncludePaths.Add(@"C:\ChecksumLib");

        // -------------------------
        // VCPKG OPENSSL
        // -------------------------
        string VcpkgRoot = @"C:\vcpkg";
        string VcpkgInclude = Path.Combine(VcpkgRoot, "installed", "x64-windows", "include");
        string VcpkgLib = Path.Combine(VcpkgRoot, "installed", "x64-windows", "lib");

        PublicSystemIncludePaths.Add(VcpkgInclude);

        PublicAdditionalLibraries.Add(Path.Combine(VcpkgLib, "libcrypto.lib"));
        PublicAdditionalLibraries.Add(Path.Combine(VcpkgLib, "libssl.lib"));

        // IMPORTANT (runtime DLL copy)
        PublicDelayLoadDLLs.Add("libcrypto-3-x64.dll");
        PublicDelayLoadDLLs.Add("libssl-3-x64.dll");

        string VcpkgBin = Path.Combine(VcpkgRoot,
    "installed",
    "x64-windows",
    "bin");

        RuntimeDependencies.Add(
            "$(BinaryOutputDir)/libcrypto-3-x64.dll",
            Path.Combine(VcpkgBin, "libcrypto-3-x64.dll"));

        RuntimeDependencies.Add(
            "$(BinaryOutputDir)/libssl-3-x64.dll",
            Path.Combine(VcpkgBin, "libssl-3-x64.dll"));
    }
}