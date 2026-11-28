using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Value-Add Object: a keyed integer store with add, subtract
/// and set actions.
/// </summary>
public class ValueAddExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "vadd";
	public override string ExtensionName => "Value-Add Object";
	public override string CppClassName => "ValueAddExtension";

	public override string ExportExtension(byte[] extensionData) => CreateExtension("");

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (conditionNum)
		{
			case 0: // Does the value exist?
				result.AppendLine($"{ifStatement} {instance}->GetValueCount() > 0) goto {nextLabel};");
				break;
			default:
				result.AppendLine($"// Value-Add condition {conditionNum} not implemented");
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
			case 0: // Add to value
				result.AppendLine($"{instance}->AddValue({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)});");
				break;
			case 1: // Subtract from value
				result.AppendLine($"{instance}->SubtractValue({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)});");
				break;
			case 2: // Set value
				result.AppendLine($"{instance}->SetValue({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)});");
				break;
			case 3: // Delete value
				result.AppendLine($"{instance}->DeleteValue({EvaluateExpression(eventBase, 0)});");
				break;
			case 4: // Clear
				result.AppendLine($"{instance}->Clear();");
				break;
			default:
				result.AppendLine($"// Value-Add action {actionNum} not implemented");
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
			_ => $"0 /* Value-Add expression {expression.Num} not implemented */",
		};
	}

	#endregion
}
