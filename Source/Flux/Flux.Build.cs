using UnrealBuildTool;
public class Flux : ModuleRules {
 public Flux(ReadOnlyTargetRules Target):base(Target) {
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PrivateDependencyModuleNames.AddRange(new[]{"RHI","RenderCore","ImageCore"});
 PrivateDependencyModuleNames.AddRange(new[]{"ApplicationCore","Niagara"});
 bool DesktopFireGuard=Target.Platform==UnrealTargetPlatform.Win64 && Target.Type!=TargetType.Server && Target.Type!=TargetType.Program && Target.bCompileAgainstEngine;
 PrivateDefinitions.Add("FLUX_REJOIN_DESKTOP="+(DesktopFireGuard?"1":"0"));
 if(DesktopFireGuard) PrivateDependencyModuleNames.Add("Slate");
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","SlateCore","ProceduralMeshComponent"});
 }
}

