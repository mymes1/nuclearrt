using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Save Game Object. Values are recorded under a name and the
/// whole set is written to (or read from) a save slot on disk.
/// </summary>
public class SaveGameExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "svgm";
	public override string ExtensionName => "Save Game Object";
	public override string CppClassName => "SaveGameExtension";

	public override string ExportExtension(byte[] extensionData) => CreateExtension("");

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (conditionNum)
		{
			case 0: // Does the save exist?
				result.AppendLine($"{ifStatement} {instance}->HasSave({EvaluateExpression(eventBase, 0)}.GetStringValue())) goto {nextLabel};");
				break;
			default:
				result.AppendLine($"// Save Game condition {conditionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion

	#region Actions

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (actionNum)
		{
			case 0: // Save value
				result.AppendLine($"{instance}->SaveValue({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)});");
				break;
			case 1: // Delete value
				result.AppendLine($"{instance}->DeleteValue({EvaluateExpression(eventBase, 0)});");
				break;
			case 2: // Clear
				result.AppendLine($"{instance}->Clear();");
				break;
			case 3: // Save to file
				result.AppendLine($"{instance}->SaveToFile({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 4: // Load from file
				result.AppendLine($"{instance}->LoadFromFile({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 5: // Delete save
				result.AppendLine($"{instance}->DeleteSave({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			default:
				result.AppendLine($"// Save Game action {actionNum} not implemented");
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
			0 => $"{instance}->GetValue({EvaluateExpression(eventBase, 0)})",
			1 => $"{instance}->GetValueCount()",
			_ => $"0 /* Save Game expression {expression.Num} not implemented */",
		};
	}

	#endregion
}
