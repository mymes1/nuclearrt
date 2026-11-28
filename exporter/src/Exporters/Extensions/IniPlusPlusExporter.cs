using CTFAK.Memory;
using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class IniPlusPlusExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "\u00A0\u0053\u00FD\u0012";
	public override string ExtensionName => "Ini++ Unicode";
	public override string CppClassName => "IniPlusPlusExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new ByteReader(extensionData);

		string DefaultFile = reader.ReadBoolean().ToString().ToLower();
		string ReadOnly = reader.ReadBoolean().ToString().ToLower();
		string DefaultFilePath = reader.ReadAscii(259).Split('\0')[0];
		reader.Skip(3);
		byte BaseFolder = reader.ReadByte();
		reader.Skip(3);
		string InitialData = reader.ReadAscii(2999).TrimEnd('\0');
		reader.Skip(1);
		string CreateFolders = reader.ReadBoolean().ToString().ToLower();
		string EnableAutoSave = reader.ReadBoolean().ToString().ToLower();
		string UseStandardSettings = reader.ReadBoolean().ToString().ToLower();
		string UseCompression = reader.ReadBoolean().ToString().ToLower();
		string UseEncryption = reader.ReadBoolean().ToString().ToLower();
		string EncryptionKey = reader.ReadAscii(31).TrimEnd('\0');
		reader.Skip(97);
		string NewLine = reader.ReadBoolean().ToString().ToLower();
		string NewLineText = reader.ReadAscii(9).TrimEnd('\0');
		reader.Skip(1);
		string AlwaysQuoteStrings = reader.ReadBoolean().ToString().ToLower();
		reader.Skip(3);
		byte RepeatedGroups = reader.ReadByte();
		reader.Skip(3);
		byte RepeatedItems = reader.ReadByte();
		byte UndoBufferSize = reader.ReadByte();
		byte RedoBufferSize = reader.ReadByte();
		reader.Skip(1);
		string SaveRepeatedItems = reader.ReadBoolean().ToString().ToLower();
		string EscapeCharsInGroupNames = reader.ReadBoolean().ToString().ToLower();
		string EscapeCharsInItemNames = reader.ReadBoolean().ToString().ToLower();
		string EscapeCharsInItemValues = reader.ReadBoolean().ToString().ToLower();
		string CaseSensitive = reader.ReadBoolean().ToString().ToLower();
		string GlobalData = reader.ReadBoolean().ToString().ToLower();
		string Index1Based = reader.ReadBoolean().ToString().ToLower();
		string EnableAutoLoad = reader.ReadBoolean().ToString().ToLower();
		string LoadAndSaveSubGroups = reader.ReadBoolean().ToString().ToLower();
		string AllowEmptyGroups = reader.ReadBoolean().ToString().ToLower();
		string GlobalDataKey = reader.ReadAscii(31).TrimEnd('\0');

		return CreateExtension($"{DefaultFile}, {ReadOnly}, \"{DefaultFilePath}\", {BaseFolder}, \"{InitialData}\", {CreateFolders}, {EnableAutoSave}, {UseStandardSettings}, {UseCompression}, {UseEncryption}, \"{EncryptionKey}\", {NewLine}, \"{NewLineText}\", {AlwaysQuoteStrings}, {RepeatedGroups}, {RepeatedItems}, {UndoBufferSize}, {RedoBufferSize}, {SaveRepeatedItems}, {EscapeCharsInGroupNames}, {EscapeCharsInItemNames}, {EscapeCharsInItemValues}, {CaseSensitive}, {GlobalData}, {Index1Based}, {EnableAutoLoad}, {LoadAndSaveSubGroups}, {AllowEmptyGroups}, \"{GlobalDataKey}\"");
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (conditionNum)
		{
			case 0:
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->CurrentGroupExists()) goto {nextLabel};");
				break;
			case 1:
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->CurrentGroupItemExists({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})) goto {nextLabel};");
				break;
			// case 2:
			//     return CurrentGroupCompareHashedItem(cnd);
			// case 3:?
			//     return GroupCompareHashedItem(cnd);
			case 4:
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->GroupExists({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})) goto {nextLabel};");
				break;
			case 5:
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->GroupItemExists({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})) goto {nextLabel};");
				break;
			case 6: // Current group is empty
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->CurrentGroupEmpty()) goto {nextLabel};");
				break;
			case 7: // Group is empty
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->GroupEmpty({E(eventBase, 0)})) goto {nextLabel};");
				break;
			case 8: // Current group item is empty
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->IsCurrentGroupItemEmpty({E(eventBase, 0)})) goto {nextLabel};");
				break;
			case 9: // Group item is empty
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->IsGroupItemEmpty({E(eventBase, 0)}, {E(eventBase, 1)})) goto {nextLabel};");
				break;
			case 10: // Current group item compares to a value
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->CurrentGroupCompareItemValue({E(eventBase, 0)}, {E(eventBase, 1)}, {E(eventBase, 2)})) goto {nextLabel};");
				break;
			case 11: // Group item compares to a value
				result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->GroupCompareItemValue({E(eventBase, 0)}, {E(eventBase, 1)}, {E(eventBase, 2)}, {E(eventBase, 3)})) goto {nextLabel};");
				break;
			// case 18:
			//     return HasUndo();
			// case 19:
			//     return HasRedo();
			default:
				result.AppendLine($"// Ini++ condition {conditionNum} not implemented");
				result.AppendLine($"goto {nextLabel};");
				break;
		}

		return result.ToString();
	}

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (actionNum)
		{
			case 0:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SetCurrentGroup({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)});");
				break;
			case 1:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SetCurrentGroupItemValue({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)});");
				break;
			case 2:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SetCurrentGroupItemString({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)});");
				break;
			// case 3 used to write a hashed string; the hash lives in the runtime so the
			// action simply writes the (already hashed) value.
			case 3:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SetCurrentGroupItemString({E(eventBase, 0)}, {E(eventBase, 1)});");
				break;
			case 4: // Save object position in the current group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SaveObjectInCurrentGroup((ObjectInstance*)*({GetSelector(eventBase.ObjectInfo, eventBase.ObjectType)}.begin()));");
				break;
			case 5: // Load object position from the current group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->LoadObjectInCurrentGroup((ObjectInstance*)*({GetSelector(eventBase.ObjectInfo, eventBase.ObjectType)}.begin()));");
				break;
			case 6: // Save position in the current group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SavePositionInCurrentGroup((ObjectInstance*)*({GetSelector(eventBase.ObjectInfo, eventBase.ObjectType)}.begin()));");
				break;
			case 7: // Save global values in the current group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SaveGlobalValues();");
				break;
			case 8: // Load global values from the current group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->LoadGlobalValues();");
				break;
			case 9:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->DeleteCurrentGroup();");
				break;
			case 10:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->DeleteCurrentGroupItem({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)});");
				break;
			case 11: // Rename the current group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->RenameCurrentGroup({E(eventBase, 0)});");
				break;
			case 12: // Rename the current group item
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->RenameCurrentGroupItemTo({E(eventBase, 0)});");
				break;
			case 13: // Move an item from the current group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->MoveItemToGroup({E(eventBase, 0)}, {E(eventBase, 1)}, {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->GetCurrentGroup());");
				break;
			case 14:
			 	result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SetItemValue({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[3].Loader, eventBase)});");
			 	break;
			case 15:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SetItemString({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)});");
			 	break;
			case 16: // Write a string in a group item
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SetItemString({E(eventBase, 0)}, {E(eventBase, 1)}, {E(eventBase, 2)});");
				break;
			case 17: // Save object in a group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SaveObjectInGroup({E(eventBase, 0)}, (ObjectInstance*)*({GetSelector(eventBase.ObjectInfo, eventBase.ObjectType)}.begin()));");
				break;
			case 18: // Load object from a group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->LoadObjectFromGroup({E(eventBase, 0)}, (ObjectInstance*)*({GetSelector(eventBase.ObjectInfo, eventBase.ObjectType)}.begin()));");
				break;
			case 19: // Save position in a group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->SavePositionInGroup({E(eventBase, 0)}, (ObjectInstance*)*({GetSelector(eventBase.ObjectInfo, eventBase.ObjectType)}.begin()));");
				break;
			case 22: // Rename a group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->RenameGroup({E(eventBase, 0)}, {E(eventBase, 1)});");
				break;
			case 23: // Rename a group item
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->RenameGroupItem({E(eventBase, 0)}, {E(eventBase, 1)}, {E(eventBase, 2)});");
				break;
			case 24: // Move an item inside its group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->MoveGroupItem({E(eventBase, 0)}, {E(eventBase, 1)}, {E(eventBase, 2)});");
				break;
			case 25: // Move an item to another group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->MoveItemToGroup({E(eventBase, 0)}, {E(eventBase, 1)}, {E(eventBase, 2)});");
				break;
			case 26: // Copy a group
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->CopyGroup({E(eventBase, 0)}, {E(eventBase, 1)});");
				break;
			case 27: // Copy an item
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->CopyGroupItem({E(eventBase, 0)}, {E(eventBase, 1)}, {E(eventBase, 2)});");
				break;
			case 28:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->DeleteGroup({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)});");
				break;
			case 29:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->DeleteGroupItem({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)});");
				break;
			// case 30:
			// 	DeleteMassItem(act);
			// 	break;
			// case 31:
			// 	DeleteWithPatterns(act);
			// 	break;
			case 32:
			 	result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->ClearINI();");
			 	break;
			case 44:
				result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->Save();");
				break;
			// case 79:
			// 	Undo();
			// 	break;
			// case 80:
			// 	Redo();
			// 	break;
			default:
				result.AppendLine($"// Ini++ action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	/// <summary>Shorthand for "convert the expression at this item index".</summary>
	static string E(EventBase eventBase, int index)
	{
		return ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[index].Loader, eventBase);
	}

	public override string ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string result;

		switch (expression.Num)
		{
			case 0:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentGroupItemValue(";
				break;
			case 1:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentGroupItemString(";
				break;
			// case 2 / 3 returned the position of a group in the internal hash, which
			// has no equivalent here.
			case 4:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentGroupItemNameFromID(";
				break;
			case 5:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentGroupValueFromID(";
				break;
			case 6:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentGroupStringFromID(";
				break;
			case 7:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentGroupItemCount()";
				break;
			case 8:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetItemValue(";
				break;
			case 9:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetItemString(";
				break;
			case 12:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetGroupFromID(";
				break;
			case 13:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetItemNameFromID(";
				break;
			case 14:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetGroupStringFromID(";
				break;
			case 15:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetGroupValueFromID(";
				break;
			case 16:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetGroupCount()";
				break;
			case 17:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetGroupItemCount(";
				break;
			case 18:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetTotalItemCount()";
				break;
			case 25:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetIniAsStringExpr()";
				break;
			case 26:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetHashedString(";
				break;
			case 28:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetEscapedString(";
				break;
			case 29:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetUnescapedString(";
				break;
			case 34:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetIniAsCSVExpr()";
				break;
			// case 36 / 37: unique item count / item part need the raw INI text,
			// which the mINI based storage does not keep.
			case 38:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentGroup()";
				break;
			case 39:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentGroupAsString()";
				break;
			case 40:
				result = $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->GetCurrentFilePath()";
				break;
			default:
				result = $"0 /* Ini++ expression {expression.Num} not implemented */";
				break;
		}

		return result;
	}
}
