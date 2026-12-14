using UnrealBuildTool;
public class IceCatchEditorTarget:TargetRules{
 public IceCatchEditorTarget(TargetInfo t):base(t){
 Type=TargetType.Editor;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("IceCatch");
 }
}
