using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Window Control object. The game uses it to apply the stored
/// screen size and to centre the window.
///
/// There is no window to resize on Android, so the actions are translated into
/// the object recording the requested geometry; FrameWinXSize and FrameWinYSize
/// still have to return real numbers because the game positions the window with
/// them.
/// </summary>
public class WindowControlExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "kcwc";
	public override string ExtensionName => "Window Control";
	public override string CppClassName => "WindowControlExtension";

	public override string ExportExtension(byte[] extensionData) => CreateExtension("");

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		return string.Empty;
	}

	#endregion

	#region Actions

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (actionNum)
		{
			case 0: // Set horizontal size
				result.AppendLine($"{instance}->SetHorizontalSize({EvaluateExpression(eventBase, 0)});");
				break;
			case 1: // Set vertical size
				result.AppendLine($"{instance}->SetVerticalSize({EvaluateExpression(eventBase, 0)});");
				break;
			case 2: // Set horizontal position
				result.AppendLine($"{instance}->SetHorizontalPosition({EvaluateExpression(eventBase, 0)});");
				break;
			case 3: // Set vertical position
				result.AppendLine($"{instance}->SetVerticalPosition({EvaluateExpression(eventBase, 0)});");
				break;
			default:
				result.AppendLine($"// Window Control action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion

	#region Expressions

	public override string ExportExpression(Expression expression, EventBase? eventBase = null)
	{
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		return expression.Num switch
		{
			0 => $"{instance}->GetFrameWidth()",
			1 => $"{instance}->GetFrameHeight()",
			_ => $"0 /* Window Control expression {expression.Num} not implemented */",
		};
	}

	#endregion
}
