using UnrealBuildTool;
using System.Collections.Generic;
public class RollerCombatPrototypeEditorTarget : TargetRules
{
    public RollerCombatPrototypeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("RollerCombatPrototype");
    }
}
