using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using CTFAK.CCN.Chunks.Objects;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MFA.MFAObjectLoaders;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;

public static class ExtensionExporterRegistry
{
	private static readonly List<ExtensionExporter> exporters =
	[
		new ButtonObjectExporter(),
		new IniExporter(),
		new LayerObjectExporter(),
		new GlobalStoreXExporter(),
		new PerspectiveExporter(),
		new IniPlusPlusExporter(),
		new EasingObjectExporter(),
		new XBOXGamepadExporter(),
		new CrasherExporter(),
		new ArrayExporter(),
		new AssArrayExporter(),
		new BackgroundSystemBoxExporter(),
		new TextBlitterExporter(),
		new FileExporter(),
		new ViewportExporter(),
		new ZipExporter(),
		new SaveGameExporter(),
		new ValueAddExporter(),
		new StoreXExporter(),
		new CypherObjectExporter(),
		new MooClickExporter(),
		new StringParserExporter(),
		new WindowControlExporter(),
		new DirectShowExporter(),
		new AdvCommentExporter(),
		new commentorExporter(),
		new FModObjectExporter(),
		new IntegerSplitExporter(),
		new SecToHMSExporter(),
		new KcRuntimeExporter(),
		new storefloatExporter(),
		new SubApplicationExporter()
	];

	public static ExtensionExporter? GetExporterByObjectInfo(int objectInfo, int frameIndex)
	{
		//get the object info from the frame
		var oi = ExpressionConverter.GetObject(objectInfo, frameIndex);

		// Resolve by the extension name recorded in the MFA, falling back to the
		// identifier embedded in the CCN.
		ObjectInfo? obj = Exporter.Instance.GameData.frameitems.GetValueOrDefault(oi.Item1);
		if (obj != null)
			return GetExporterForObject(obj, oi.Item1);

		return null;
	}

	/// <summary>
	/// Resolves an exporter for an object, preferring the extension name recorded
	/// in the MFA. Falls back to the identifier when no name is available.
	/// </summary>
	public static ExtensionExporter? GetExporterForObject(ObjectInfo objectInfo, int objectHandle)
	{
		if (objectInfo?.properties is ObjectCommon common)
		{
			ExtensionExporter? byName = GetExporterByName(ExtensionDisplayName(objectHandle, objectInfo.name));
			if (byName != null)
				return byName;

			return GetExporter(common.Identifier);
		}

		return null;
	}

	/// <summary>
	/// Resolves an exporter from the human readable extension name reported by the
	/// editor (for example "Text Blitter"). Identifiers are opaque and vary between
	/// builds of the same extension, so the name is the reliable key.
	/// </summary>
	public static ExtensionExporter? GetExporterByName(string? extensionDisplayName)
	{
		if (string.IsNullOrEmpty(extensionDisplayName))
			return null;

		return exporters.Find(e =>
			!string.IsNullOrEmpty(e.ExtensionName) &&
			e.ExtensionName.Equals(extensionDisplayName, StringComparison.OrdinalIgnoreCase));
	}

	public static ExtensionExporter GetExporter(string extensionName)
	{
		ExtensionExporter? exporter = exporters.Find(e => e.CanHandle(extensionName));

		if (exporter == null && !string.IsNullOrEmpty(extensionName) && reportedIdentifiers.Add(extensionName))
		{
			string escaped = string.Join("", extensionName.Select(c => $"\\u{((int)c):X4}"));
			Console.WriteLine($"Unsupported extension \"{extensionName}\" ({escaped})");
		}

		return exporter;
	}

	// Identifiers are reported once each instead of once per event.
	private static readonly HashSet<string> reportedIdentifiers = new();

	/// <summary>
	/// Maps a CCN object handle to the editor name of the extension it uses, by
	/// matching handles and names against the MFA, which stores extension names
	/// alongside the object definitions. Identifiers are opaque and vary between
	/// builds of the same extension, so the name is what exporters key off.
	/// </summary>
	public static string? ExtensionDisplayName(int objectHandle, string objectName)
	{
		if (extensionNamesByHandle != null)
			return extensionNamesByHandle.GetValueOrDefault(objectHandle);

		extensionNamesByHandle = new Dictionary<int, string?>();

		try
		{
			var mfaData = Exporter.Instance?.MfaData;
			if (mfaData?.Frames == null)
				return null;

			// MFA object handles line up with the CCN handles; the name is checked
			// as well so a mismatch cannot silently attach the wrong extension.
			var namesByHandle = new Dictionary<int, string>();
			foreach (var frame in mfaData.Frames)
			{
				foreach (var item in frame.Items)
				{
					if (item.Loader is MFAExtensionObject extensionObject && !string.IsNullOrEmpty(extensionObject.ExtensionName))
						namesByHandle[item.Handle] = extensionObject.ExtensionName;
				}
			}

			foreach (var pair in Exporter.Instance!.GameData.frameitems)
			{
				if (pair.Value.properties is ObjectCommon common)
					extensionNamesByHandle[pair.Key] = namesByHandle.GetValueOrDefault(pair.Key);
			}
		}
		catch
		{
			// The MFA is optional; without it exporters fall back to identifiers.
		}

		return extensionNamesByHandle.GetValueOrDefault(objectHandle);
	}

	private static Dictionary<int, string?>? extensionNamesByHandle;
}

public abstract class ExtensionExporter
{
	public abstract string ObjectIdentifier { get; }
	public abstract string ExtensionName { get; }
	public abstract string CppClassName { get; }

	public abstract string ExportExtension(byte[] extensionData);

	public virtual bool IsTrueEvent(int conditionNum)
	{
		//this is kinda shit
		// extension actions/conditions should be written like any other action/condition
		return false;
	}

	public virtual string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		return $"// Extension condition {ExtensionName}:{conditionNum} not implemented";
	}

	public virtual string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		return $"// Extension action {ExtensionName}:{actionNum} not implemented";
	}

	public virtual string ExportExpression(Expression expression, EventBase eventBase = null)
	{
		return $"0 /* Extension expression {ExtensionName}:{expression.Num} not implemented */";
	}

	public virtual bool CanHandle(string? extensionName)
	{
		if (string.IsNullOrEmpty(extensionName))
			return false;

		// Identifiers are preferred, but the display name is accepted too so an
		// extension is still found when only its name is known.
		return ObjectIdentifier.Equals(extensionName, StringComparison.OrdinalIgnoreCase)
			|| ExtensionName.Equals(extensionName, StringComparison.OrdinalIgnoreCase);
	}

	protected string CreateExtension(string parameters)
	{
		return parameters;
	}

	protected string GetExtensionInstance(int objectInfo, int objectType)
	{
		string selector = GetSelector(objectInfo, objectType);
		return $"(({CppClassName}*)*({selector}.begin()))";
	}

	protected string GetExtensionInstanceLoop()
	{
		return $"(({CppClassName}*)instance)";
	}

	public string GetSelector(int objectInfo, int objectType)
	{
		return ExpressionConverter.GetSelector(objectInfo, objectType);
	}

	public string EvaluateExpression(EventBase eventBase, int num)
	{
		ExpressionParameter expressionParam = (ExpressionParameter)eventBase.Items[num].Loader;
		return ExpressionConverter.ConvertExpression(expressionParam, eventBase);
	}
}
