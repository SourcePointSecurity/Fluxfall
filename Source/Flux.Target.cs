using UnrealBuildTool;
public class FluxTarget : TargetRules {
 public FluxTarget(TargetInfo Target):base(Target) {
 Type=TargetType.Game;
 if (Target.Configuration==UnrealTargetConfiguration.Shipping) BuildVersion="1.2.0";
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("Flux");
 }
}
