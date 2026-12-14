using UnrealBuildTool;
public class IceCatch:ModuleRules{
 public IceCatch(ReadOnlyTargetRules t):base(t){
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","EnhancedInput","AIModule","GameplayTasks","NavigationSystem"});
 }
}
