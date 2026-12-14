using UnrealBuildTool;
public class IceCatchTarget:TargetRules{
 public IceCatchTarget(TargetInfo t):base(t){
 Type=TargetType.Game;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("IceCatch");
 }
}
