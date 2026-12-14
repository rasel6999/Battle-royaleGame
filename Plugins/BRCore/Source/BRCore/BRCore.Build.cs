using UnrealBuildTool;

public class BRCore : ModuleRules
{
	public BRCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"NetCore",
			"AIModule",	// bot Behavior Tree service
			"UMG",		// HUD widget
			"Slate",
			"SlateCore"
		});
	}
}
