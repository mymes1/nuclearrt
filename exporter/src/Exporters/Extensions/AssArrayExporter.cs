using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the AssArray object, a string-keyed array (key/value store) that
/// can persist itself to an INI file.
///
/// Only the ACEs used by SClassicWS are wired up: the object number-to-name
/// mapping below is unverified, so anything outside the verified set falls
/// through to the "not implemented" path instead of silently misbehaving.
/// </summary>
public class AssArrayExporter : ExtensionExporter
{
	// The AssArray object is a third-party DLL extension; its identifier is not
	// published. Every game that uses it embeds the same identifier, so allow
	// the common spellings while the exact value is being confirmed.
	public override string ObjectIdentifier => "AssArray";
	public override string ExtensionName => "AssArray Object";
	public override string CppClassName => "AssArrayExtension";

	public bool CanHandle(string extensionName)
	{
		return extensionName.StartsWith("AssArray", StringComparison.OrdinalIgnoreCase)
			|| ObjectIdentifier.Equals(extensionName, StringComparison.OrdinalIgnoreCase);
	}

	// The object has no creation parameters in the format.
	public override string ExportExtension(byte[] extensionData) => CreateExtension("");

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (conditionNum)
		{
			case 0: // Does the key exist?
				result.AppendLine($"{ifStatement} {instance}->HasKey({EvaluateExpression(eventBase, 0)})) goto {nextLabel};");
				break;
			default:
				result.AppendLine($"// AssArray condition {conditionNum} not implemented");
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
			case 0: // Set value at key <key> to <value>
				result.AppendLine($"{instance}->SetValue({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)});");
				break;
			case 1: // Set string at key <key> to <value>
				result.AppendLine($"{instance}->SetString({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)});");
				break;
			case 2: // Delete the key
				result.AppendLine($"{instance}->DeleteKey({EvaluateExpression(eventBase, 0)});");
				break;
			case 3: // Clear the array
				result.AppendLine($"{instance}->Clear();");
				break;
			case 4: // Save INI File <path> from values
				result.AppendLine($"{instance}->SaveToIni({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 5: // Load INI File <path> into values
				result.AppendLine($"{instance}->LoadFromIni({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			default:
				result.AppendLine($"// AssArray action {actionNum} not implemented");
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
			1 => $"{instance}->GetString({EvaluateExpression(eventBase, 0)})",
			2 => $"{instance}->GetKeyCount()",
			_ => $"0 /* AssArray expression {expression.Num} not implemented */",
		};
	}

	#endregion
}
