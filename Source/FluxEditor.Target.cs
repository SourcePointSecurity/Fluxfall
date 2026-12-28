using UnrealBuildTool;
public class FluxEditorTarget : TargetRules {
 public FluxEditorTarget(TargetInfo Target):base(Target) {
 Type=TargetType.Editor;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("Flux");
 }
}
