using UnrealBuildTool;
using System.Collections.Generic;
public class OperationBodycamTarget : TargetRules
{
	public OperationBodycamTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("OperationBodycam");
	}
}
