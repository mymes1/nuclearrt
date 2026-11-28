using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Direct Show object, which the game uses for background music
/// and the intro movies.
///
/// The object's own alterable values are handled by the generic alterable value
/// actions, so only its named actions, conditions and expressions are mapped
/// here.
/// </summary>
public class DirectShowExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "dshw";
	public override string ExtensionName => "Direct Show";
	public override string CppClassName => "DirectShowExtension";

	public override string ExportExtension(byte[] extensionData) => CreateExtension("");

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (conditionNum)
		{
			case 0: // Is the video playing?
				result.AppendLine($"{ifStatement} {instance}->IsPlaying().GetIntValue() != 0) goto {nextLabel};");
				break;
			case 1: // Has the video finished?
				result.AppendLine($"{ifStatement} {instance}->IsPlaying().GetIntValue() == 0) goto {nextLabel};");
				break;
			default:
				result.AppendLine($"// Direct Show condition {conditionNum} not implemented");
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
			case 0: // Load video
				result.AppendLine($"{instance}->LoadVideo({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 1: // Play video
				result.AppendLine($"{instance}->PlayVideo();");
				break;
			case 2: // Stop video
				result.AppendLine($"{instance}->StopVideo();");
				break;
			case 3: // Pause video
				result.AppendLine($"{instance}->PauseVideo();");
				break;
			case 4: // Set loop on
				result.AppendLine($"{instance}->SetLoop(1);");
				break;
			case 5: // Set loop off
				result.AppendLine($"{instance}->SetLoop(0);");
				break;
			case 6: // Set rate
				result.AppendLine($"{instance}->SetRate({EvaluateExpression(eventBase, 0)});");
				break;
			case 7: // Set volume
				result.AppendLine($"{instance}->SetVolume({EvaluateExpression(eventBase, 0)});");
				break;
			case 8: // Set internal flag on
				result.AppendLine($"{instance}->SetInternalFlag({EvaluateExpression(eventBase, 0)}, true);");
				break;
			case 9: // Set internal flag off
				result.AppendLine($"{instance}->SetInternalFlag({EvaluateExpression(eventBase, 0)}, false);");
				break;
			case 10: // Destroy
				result.AppendLine($"{instance}->Destroy();");
				break;
			default:
				result.AppendLine($"// Direct Show action {actionNum} not implemented");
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
			0 => $"{instance}->GetVolume()",
			1 => $"{instance}->GetDuration()",
			2 => $"{instance}->GetPosition()",
			3 => $"{instance}->IsPlaying()",
			_ => $"0 /* Direct Show expression {expression.Num} not implemented */",
		};
	}

	#endregion
}
