using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.Memory;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Text Blitter (txtblt). The object draws a run of text with
/// its own font, ink effect and transparency, and its text can be replaced at
/// runtime with "Change Text".
/// </summary>
public class TextBlitterExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "tlbt";
	public override string ExtensionName => "Text Blitter";
	public override string CppClassName => "TextBlitterExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new(extensionData);

		// Creation data: the font used to render the text, then the frame size.
		reader.Skip(4);
		int fontHandle = reader.ReadInt32();
		int width = reader.ReadInt32();
		int height = reader.ReadInt32();

		return CreateExtension($"{fontHandle}, {width}, {height}");
	}

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		// The blitter has no conditions of its own in this game.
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
			case 0: // Change text
				result.AppendLine($"{instance}->SetText({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 1: // Set ink effect
				result.AppendLine($"{instance}->SetInkEffect({EvaluateExpression(eventBase, 0)});");
				break;
			case 2: // Set semi-transparency
				result.AppendLine($"{instance}->SetSemiTransparency({EvaluateExpression(eventBase, 0)});");
				break;
			case 3: // Start
				result.AppendLine($"{instance}->Start();");
				break;
			case 4: // Stop
				result.AppendLine($"{instance}->Stop();");
				break;
			case 5: // Set direction
				result.AppendLine($"{instance}->SetDirection({EvaluateExpression(eventBase, 0)});");
				break;
			case 6: // Set speed
				result.AppendLine($"{instance}->SetSpeed({EvaluateExpression(eventBase, 0)});");
				break;
			case 7: // Set deceleration
				result.AppendLine($"{instance}->SetDeceleration({EvaluateExpression(eventBase, 0)});");
				break;
			case 8: // Set X position
				result.AppendLine($"{instance}->SetXPosition({EvaluateExpression(eventBase, 0)});");
				break;
			case 9: // Set Y position
				result.AppendLine($"{instance}->SetYPosition({EvaluateExpression(eventBase, 0)});");
				break;
			case 10: // Bring to front
				result.AppendLine($"{instance}->BringToFront();");
				break;
			case 11: // Make invisible
				result.AppendLine($"{instance}->MakeInvisible();");
				break;
			case 12: // Reappear
				result.AppendLine($"{instance}->Reappear();");
				break;
			case 13: // Destroy
				result.AppendLine($"{instance}->Destroy();");
				break;
			default:
				result.AppendLine($"// Text Blitter action {actionNum} not implemented");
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
			0 => $"{instance}->GetNumLines()",
			_ => $"0 /* Text Blitter expression {expression.Num} not implemented */",
		};
	}

	#endregion
}
