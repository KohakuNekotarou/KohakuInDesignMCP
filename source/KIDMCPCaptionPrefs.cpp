//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - Caption Setup in the scripting DOM (2026-11-01).
//
//  WHY (2026-11-01). Measured: the DOM has no Caption Setup - `dom find=caption` answers a text variable's preference alone - so no script can read or set what Object > Captions > Caption Setup
//  holds (ILinkCaptionPrefs). This is the surface of the plug-in KohakuExtendScriptCaptionPrefs
//  (https://github.com/KohakuNekotarou/KohakuExtendScriptCaptionPrefs), in this plug-in's names:
//
//      app.kesCaptionPreferences / document.kesCaptionPreferences     (the application's defaults, or that document's)
//          .kesCaptionAlignment          "Below", "Above", "Left", "Right"
//          .kesFrameOffset               a number, in the document's vertical unit - finite, no farther than 1e15 points
//          .kesCaptionParagraphStyleID   a paragraph style's id (one where the preferences live), or 0 for none
//          .kesCaptionLayerName          a string
//          .kesGroupCaptionWithImage     a boolean
//          .kesCaptionLines              a collection: .count(), [n], .kesAdd(before, metadata, after)
//              [n].kesBeforeString, .kesLinkInfoProviderName, .kesAfterString, .kesRemove()
//          .kesGetNumInfoProviders(), .kesGetInfoProviderDescriptionString(n)   what a line's metadata can be
//
//  TWO THINGS DIFFER FROM THE PLUG-IN IT COMES FROM, BOTH MEASURED OR THE SDK'S OWN RULE:
//    - THE DOCUMENT THE SCRIPT NAMED: the original always takes the active context's preferences, so a document behind the front one could not be asked. Here the object the script holds says
//      whose they are (PrefsScriptProvider::QueryPreferences), and document gets the property too.
//    - THROUGH A COMMAND: the original writes the interface directly, which is not undone. NOT kSetLinkCaptionPrefsCmdBoss, the product's own dialog's (linksui/GenerateLinkCaptionDialogController.cpp): it sets the active
//      context's preferences whatever its item list says (measured: a document at the back was asked, the one in front changed; so did app's). KIDMCPSetCaptionPrefsCmd below sets what its item list names, and is undone the same way.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "ICommand.h"
#include "IDataBase.h"
#include "IIntData.h"
#include "ILinkCaptionPrefs.h"
#include "ILinkInfoProvider.h"
#include "ILinksUIPanelPrefs.h"
#include "IMeasurementSystem.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IScriptUtils.h"
#include "ISession.h"
#include "IStyleInfo.h"
#include "IUnitOfMeasure.h"
#include "IUnitOfMeasureSettings.h"

// General includes:
#include "CmdUtils.h"
#include "Command.h"
#include "CProxyScript.h"
#include "CScriptProvider.h"
#include "ErrorUtils.h"
#include "LinksID.h"					// kLinkCaptionPrefsImpl, through the boss in the .fr
#include "PersistUtils.h"
#include "PreferenceUtils.h"			// QuerySessionPreferences
#include "PrefsScriptProvider.h"
#include "ScriptData.h"
#include "ScriptingID.h"				// kInvalidParameterError
#include "UIDList.h"
#include "Utils.h"

#include <cmath>
#include <functional>
#include <string>
#include <vector>

// Project includes:
#include "KIDMCPID.h"
#include "KIDMCPScriptingDefs.h"


namespace
{

/** PrefsScriptProvider::QueryPreferences is protected, and what it answers is what both providers here need: whose preferences a script's object stands for. */
struct PrefsAccess : public PrefsScriptProvider
{
	using PrefsScriptProvider::QueryPreferences;
};

/** The preferences a script's object stands for: `prefsScript` is app's or a document's kesCaptionPreferences. Caller owns the reference. */
ILinkCaptionPrefs* QueryCaptionPrefs(const IScriptRequestData* data, const IScript* prefsScript)
{
	return static_cast<ILinkCaptionPrefs*>(PrefsAccess::QueryPreferences(data, prefsScript, IID_ILINKCAPTIONPREFS));
}

/** A refusal in words: the global error carries them, and the script throws them instead of a bare "invalid parameter". */
/** The words before and after a caption line's metadata, at most - as InDesign's own caption setup takes them (2026-12-11,
	a review: a million characters were taken, and made a caption that never fit its frame). */
const int32 kCaptionWordsMax = 128;

ErrorCode Refuse(const std::string& why)
{
	PMString text;
	text.SetUTF8String(std::string("kes: ") + why);
	text.SetTranslatable(kFalse);
	ErrorUtils::PMSetGlobalErrorCode(kInvalidParameterError, &text);
	return kInvalidParameterError;
}

/** Whether `style` is one of the paragraph styles of `db`, the database the preferences live in. */
bool ParagraphStyleIn(IDataBase* db, UID style)
{
	if (db == nil || style == kInvalidUID || !db->IsValidUID(style))
		return false;
	InterfacePtr<IStyleInfo> info(db, style, UseDefaultIID());
	return info != nil && info->GetStyleType() == IStyleInfo::kParagraphStyle;
}

/** The farthest caption offset taken, in points. Measured 2026-12-10: at 1e15 InDesign refuses to make the caption, in words;
	at 1e308 Create Caption kept InDesign busy past nine minutes - and the offset is saved with the document, so every later
	press of Create Caption would do the same. */
const double kFarthestOffsetPoints = 1e15;

/** Sets them the way the product's dialog does: the command carries the whole set (the dialog fills every field), and the object they are on is its item list. */
ErrorCode EditCaptionPrefs(const IScriptRequestData* data, const IScript* prefsScript, const std::function<void(ILinkCaptionPrefs*)>& edit)
{
	InterfacePtr<ILinkCaptionPrefs> prefs(QueryCaptionPrefs(data, prefsScript));
	if (prefs == nil)
		return kFailure;
	InterfacePtr<ICommand> command(CmdUtils::CreateCommand(kKIDMCPSetCaptionPrefsCmdBoss));
	InterfacePtr<ILinkCaptionPrefs> carried(command, UseDefaultIID());
	if (command == nil || carried == nil)
		return kFailure;
	carried->CopyFrom(prefs);
	edit(carried);
	command->SetItemList(UIDList(::GetUIDRef(prefs)));
	return CmdUtils::ProcessCommand(command);
}

/** The vertical unit of the document or the defaults the preferences belong to. Caller owns the reference; nil means points. */
IUnitOfMeasure* QueryUnit(const IScriptRequestData* data, const IScript* prefsScript)
{
	InterfacePtr<IUnitOfMeasureSettings> settings(static_cast<IUnitOfMeasureSettings*>(PrefsAccess::QueryPreferences(data, prefsScript, IID_IUNITOFMEASURESETTINGS)));
	InterfacePtr<IMeasurementSystem> system(GetExecutionContextSession(), UseDefaultIID());
	if (settings == nil || system == nil)
		return nil;
	const int32 location = system->Location(settings->GetYUnitOfMeasure());
	return (location >= 0) ? system->QueryUnitOfMeasure(location) : nil;
}

const char* AlignmentWord(ILinkCaptionPrefs::CaptionAlignment alignment)
{
	switch (alignment)
	{
		case ILinkCaptionPrefs::kAlignAbove:	return "Above";
		case ILinkCaptionPrefs::kAlignLeft:		return "Left";
		case ILinkCaptionPrefs::kAlignRight:	return "Right";
		default:								return "Below";
	}
}

/** A caption line's three strings, as the set holds them. */
struct Line
{
	PMString fBefore, fProvider, fAfter;
};

std::vector<Line> LinesOf(const ILinkCaptionPrefs* prefs)
{
	std::vector<Line> lines;
	const int32 count = prefs->GetNumCaptionLines();
	for (int32 i = 0; i < count; ++i)
	{
		Line line;
		line.fBefore = prefs->GetNthBeforeString(i);
		line.fProvider = prefs->GetNthLinkInfoProviderName(i);
		line.fAfter = prefs->GetNthAfterString(i);
		lines.push_back(line);
	}
	return lines;
}

void PutLines(ILinkCaptionPrefs* prefs, const std::vector<Line>& lines)
{
	prefs->ClearAllCaptionLines();
	for (size_t i = 0; i < lines.size(); ++i)
		prefs->AddNewCaptionLine(lines[i].fBefore, lines[i].fProvider, lines[i].fAfter);
}

/** The first metadata a line can show - what the one line that must remain falls back to. "" when the Links panel's list cannot be asked. */
PMString FirstInfoProvider()
{
	InterfacePtr<const ILinksUIPanelPrefs> panel(static_cast<ILinksUIPanelPrefs*>(::QuerySessionPreferences(IID_ILINKSUIPANELPREFS)));
	InterfacePtr<ILinkInfoProvider> provider((panel != nil && panel->GetNumInfoProviders() > 0) ? panel->QueryNthInfoProvider(0) : nil);
	return (provider != nil) ? provider->GetInfoDescriptionString() : PMString();
}

}	// anonymous namespace


/** The whole of Caption Setup, onto the preferences its item list names: a document's, at the back or in front, or the application's. */
class KIDMCPSetCaptionPrefsCmd : public Command
{
public:
	KIDMCPSetCaptionPrefsCmd(IPMUnknown* boss) : Command(boss) {}
	virtual ~KIDMCPSetCaptionPrefsCmd() {}
	bool16 LowMemIsOK() const { return kFalse; }

protected:
	void Do()
	{
		InterfacePtr<const ILinkCaptionPrefs> carried(this, UseDefaultIID());
		InterfacePtr<ILinkCaptionPrefs> target((fItemList.Length() > 0) ? fItemList.GetRef(0) : UIDRef(nil, kInvalidUID), UseDefaultIID());
		if (carried == nil || target == nil)
		{
			ErrorUtils::PMSetGlobalErrorCode(kFailure);
			return;
		}
		target->CopyFrom(carried);
	}

	PMString* CreateName()
	{
		PMString* const name = new PMString("Set Caption Setup");
		name->SetTranslatable(kFalse);
		return name;
	}
};

CREATE_PMINTERFACE(KIDMCPSetCaptionPrefsCmd, kKIDMCPSetCaptionPrefsCmdImpl)


/** app.kesCaptionPreferences and document.kesCaptionPreferences. */
class KIDMCPCaptionPrefsProvider : public PrefsScriptProvider
{
public:
	KIDMCPCaptionPrefsProvider(IPMUnknown* boss) : PrefsScriptProvider(boss)
	{
		DefinePreference(c_KIDMCPCaptionPreferences, p_KIDMCPCaptionPreferences);
	}

	virtual ErrorCode HandleMethod(ScriptID method, IScriptRequestData* data, IScript* script)
	{
		if (method.Get() == e_KIDMCPGetNumInfoProviders)
		{
			InterfacePtr<const ILinksUIPanelPrefs> panel(static_cast<ILinksUIPanelPrefs*>(::QuerySessionPreferences(IID_ILINKSUIPANELPREFS)));
			if (panel == nil)
				return kFailure;
			ScriptData value;
			value.SetInt32(panel->GetNumInfoProviders());
			data->AppendReturnData(script, method, value);
			return kSuccess;
		}
		if (method.Get() == e_KIDMCPGetInfoProviderDescriptionString)
		{
			ScriptData argument;
			int32 index = 0;
			if (data->ExtractRequestData(p_KIDMCPInfoProviderIndex, argument) != kSuccess || argument.GetInt32(&index) != kSuccess)
				return kFailure;
			InterfacePtr<const ILinksUIPanelPrefs> panel(static_cast<ILinksUIPanelPrefs*>(::QuerySessionPreferences(IID_ILINKSUIPANELPREFS)));
			if (panel == nil)
				return kFailure;
			if (index < 0 || index >= panel->GetNumInfoProviders())
				return Refuse("kesGetInfoProviderDescriptionString takes 0 to kesGetNumInfoProviders() - 1");
			InterfacePtr<ILinkInfoProvider> provider(panel->QueryNthInfoProvider(index));
			if (provider == nil)
				return kFailure;
			ScriptData value;
			value.SetPMString(provider->GetInfoDescriptionString());
			data->AppendReturnData(script, method, value);
			return kSuccess;
		}
		return PrefsScriptProvider::HandleMethod(method, data, script);
	}

	virtual ErrorCode AccessProperty(ScriptID property, IScriptRequestData* data, IScript* script)
	{
		switch (property.Get())
		{
			case p_KIDMCPFrameOffset:
			case p_KIDMCPCaptionParagraphStyleID:
			case p_KIDMCPCaptionLayerName:
			case p_KIDMCPGroupCaptionWithImage:
			case p_KIDMCPCaptionAlignment:
				return data->IsPropertyGet() ? Get(property, data, script) : Set(property, data, script);
			default:
				return PrefsScriptProvider::AccessProperty(property, data, script);
		}
	}

private:
	ErrorCode Get(ScriptID property, IScriptRequestData* data, IScript* script)
	{
		InterfacePtr<ILinkCaptionPrefs> prefs(QueryCaptionPrefs(data, script));
		if (prefs == nil)
			return kFailure;
		ScriptData value;
		switch (property.Get())
		{
			case p_KIDMCPFrameOffset:
			{
				InterfacePtr<IUnitOfMeasure> unit(QueryUnit(data, script));
				const PMReal points = prefs->GetFrameOffset();
				// Rounded at 1e-10 (2026-11-03: 1 mm written read back as 1.00000000000001 - the unit's round trip, not a value).
				const PMReal inUnit = (unit != nil) ? unit->PointsToUnits(points) : points;
				value = ScriptData(::Round(inUnit * 10000000000.0) / 10000000000.0);
				break;
			}
			case p_KIDMCPCaptionParagraphStyleID:
				value.SetInt32(prefs->GetCaptionParagraphStyleUID().Get());
				break;
			case p_KIDMCPCaptionLayerName:
				value.SetPMString(prefs->GetCaptionLayerName());
				break;
			case p_KIDMCPGroupCaptionWithImage:
				value.SetBoolean(prefs->GetGroupCaptionWithImage() ? kTrue : kFalse);
				break;
			default:
			{
				PMString word(AlignmentWord(prefs->GetCaptionAlignment()));
				word.SetTranslatable(kFalse);
				value.SetPMString(word);
				break;
			}
		}
		data->AppendReturnData(script, property, value);
		return kSuccess;
	}

	ErrorCode Set(ScriptID property, IScriptRequestData* data, IScript* script)
	{
		ScriptData value;
		if (data->ExtractRequestData(property.Get(), value) != kSuccess)
			return kFailure;
		switch (property.Get())
		{
			case p_KIDMCPFrameOffset:
			{
				PMReal number(0.0);
				if (value.GetPMReal(&number) != kSuccess)
					return kFailure;
				InterfacePtr<IUnitOfMeasure> unit(QueryUnit(data, script));
				const PMReal points = (unit != nil) ? unit->UnitsToPoints(number) : number;
				// Only what a caption can be made from (findings F-12): not NaN, not an infinity, not farther than the farthest.
				if (!std::isfinite(::ToDouble(number)) || !std::isfinite(::ToDouble(points)) || std::fabs(::ToDouble(points)) > kFarthestOffsetPoints)
					return Refuse("kesFrameOffset takes a number no farther than 1e15 points - not NaN, not an infinity");
				return EditCaptionPrefs(data, script, [points](ILinkCaptionPrefs* p) { p->SetFrameOffset(points); });
			}
			case p_KIDMCPCaptionParagraphStyleID:
			{
				int32 id = 0;
				if (value.GetInt32(&id) != kSuccess)
					return kFailure;
				// 0 is none; anything else is one of the paragraph styles where these preferences live (findings F-13: a page
				//  item's id here made Create Caption crash InDesign).
				if (id != 0)
				{
					InterfacePtr<ILinkCaptionPrefs> prefs(QueryCaptionPrefs(data, script));
					if (id < 0 || !ParagraphStyleIn((prefs != nil) ? ::GetDataBase(prefs) : nil, UID(static_cast<uint32>(id))))
						return Refuse("kesCaptionParagraphStyleID takes 0 (no paragraph style) or the id of a paragraph style of the same document - of the application, for app's");
				}
				const UID style(static_cast<uint32>(id));
				return EditCaptionPrefs(data, script, [style](ILinkCaptionPrefs* p) { p->SetCaptionParagraphStyleUID(style); });
			}
			case p_KIDMCPCaptionLayerName:
			{
				PMString name;
				if (value.GetPMString(name) != kSuccess)
					return kFailure;
				return EditCaptionPrefs(data, script, [name](ILinkCaptionPrefs* p) { p->SetCaptionLayerName(name); });
			}
			case p_KIDMCPGroupCaptionWithImage:
			{
				bool16 on = kFalse;
				if (value.GetBoolean(&on) != kSuccess)
					return kFailure;
				const bool group = (on != kFalse);
				return EditCaptionPrefs(data, script, [group](ILinkCaptionPrefs* p) { p->SetGroupCaptionWithImage(group); });
			}
			default:
			{
				PMString word;
				if (value.GetPMString(word) != kSuccess)
					return kFailure;
				word.SetTranslatable(kFalse);
				const std::string text = word.GetUTF8String();
				ILinkCaptionPrefs::CaptionAlignment alignment = ILinkCaptionPrefs::kAlignBelow;
				if (text == "Above")
					alignment = ILinkCaptionPrefs::kAlignAbove;
				else if (text == "Left")
					alignment = ILinkCaptionPrefs::kAlignLeft;
				else if (text == "Right")
					alignment = ILinkCaptionPrefs::kAlignRight;
				else if (text != "Below")
					return Refuse("kesCaptionAlignment is one of \"Below\", \"Above\", \"Left\", \"Right\"");
				return EditCaptionPrefs(data, script, [alignment](ILinkCaptionPrefs* p) { p->SetCaptionAlignment(alignment); });
			}
		}
	}
};

CREATE_PMINTERFACE(KIDMCPCaptionPrefsProvider, kKIDMCPCaptionPrefsProviderImpl)


/** A caption line: no id, reached by its place in .kesCaptionLines (IIntData). */
class KIDMCPCaptionLineScript : public CProxyScript
{
public:
	KIDMCPCaptionLineScript(IPMUnknown* boss) : CProxyScript(boss)
	{
		fObjectType = c_KIDMCPCaptionLine;		// as IScriptUtils::CreateProxyScriptObject is told, below
	}
	virtual ~KIDMCPCaptionLineScript() {}
};

CREATE_PMINTERFACE(KIDMCPCaptionLineScript, kKIDMCPCaptionLineScriptImpl)


/** .kesCaptionLines and its lines. */
class KIDMCPCaptionLinesProvider : public RepresentScriptProvider
{
public:
	KIDMCPCaptionLinesProvider(IPMUnknown* boss) : RepresentScriptProvider(boss) {}
	virtual ~KIDMCPCaptionLinesProvider() {}

	virtual ErrorCode HandleMethod(ScriptID method, IScriptRequestData* data, IScript* script)
	{
		if (method.Get() == e_KIDMCPAddCaptionLine)
			return Add(data, script);
		if (method.Get() == e_KIDMCPRemoveCaptionLine)
			return Remove(data, script);
		return RepresentScriptProvider::HandleMethod(method, data, script);
	}

	virtual ErrorCode AccessProperty(ScriptID property, IScriptRequestData* data, IScript* script)
	{
		switch (property.Get())
		{
			case p_KIDMCPBeforeString:
			case p_KIDMCPLinkInfoProviderName:
			case p_KIDMCPAfterString:
				return LineString(property, data, script);
			default:
				return RepresentScriptProvider::AccessProperty(property, data, script);
		}
	}

protected:
	virtual int32 GetNumObjects(const IScriptRequestData* data, IScript* parent)
	{
		InterfacePtr<ILinkCaptionPrefs> prefs(QueryCaptionPrefs(data, parent));
		return (prefs != nil) ? prefs->GetNumCaptionLines() : 0;
	}

	virtual ErrorCode AppendNthObject(const IScriptRequestData* data, IScript* parent, int32 n, ScriptList& objects)
	{
		if (data == nil || parent == nil || data->GetDesiredType() != ScriptID(c_KIDMCPCaptionLine))
			return kFailure;
		InterfacePtr<IScript> line(Utils<IScriptUtils>()->CreateProxyScriptObject(data->GetRequestContext(), kKIDMCPCaptionLineScriptBoss, c_KIDMCPCaptionLine, parent));
		InterfacePtr<IIntData> index(line, UseDefaultIID());
		if (line == nil || index == nil)
			return kFailure;
		index->Set(n);
		objects.push_back(line);
		return kSuccess;
	}

private:
	/** A line's preferences object: what it hangs from. Caller owns the reference. */
	static IScript* QueryPrefsOfLine(const IScriptRequestData* data, IScript* line)
	{
		return static_cast<IScript*>(line->QueryParent(IID_ISCRIPT, data->GetRequestContext()));
	}

	ErrorCode Add(IScriptRequestData* data, IScript* parent)
	{
		ScriptData value;
		PMString before, provider, after;
		if (data->ExtractRequestData(p_KIDMCPBeforeString, value) != kSuccess || value.GetPMString(before) != kSuccess
			|| data->ExtractRequestData(p_KIDMCPLinkInfoProviderName, value) != kSuccess || value.GetPMString(provider) != kSuccess
			|| data->ExtractRequestData(p_KIDMCPAfterString, value) != kSuccess || value.GetPMString(after) != kSuccess)
			return kFailure;
		if (before.CharCount() > kCaptionWordsMax || after.CharCount() > kCaptionWordsMax)
			return Refuse("a caption line's words before and after its metadata take 128 characters at most, as InDesign's own caption setup does");
		return EditCaptionPrefs(data, parent, [&](ILinkCaptionPrefs* p) { p->AddNewCaptionLine(before, provider, after); });
	}

	ErrorCode Remove(IScriptRequestData* data, IScript* line)
	{
		InterfacePtr<IIntData> index(line, UseDefaultIID());
		InterfacePtr<IScript> prefsScript(QueryPrefsOfLine(data, line));
		if (index == nil || prefsScript == nil)
			return kFailure;
		const int32 at = index->Get();
		return EditCaptionPrefs(data, prefsScript, [at](ILinkCaptionPrefs* p)
		{
			std::vector<Line> lines = LinesOf(p);
			if (at < 0 || at >= static_cast<int32>(lines.size()))
				return;
			lines.erase(lines.begin() + at);
			// A caption has one line at the least (the original's rule, and the dialog's): the last one taken away leaves the first metadata there is, with nothing round it.
			if (lines.empty())
			{
				Line first;
				first.fProvider = FirstInfoProvider();
				lines.push_back(first);
			}
			PutLines(p, lines);
		});
	}

	ErrorCode LineString(ScriptID property, IScriptRequestData* data, IScript* line)
	{
		InterfacePtr<IIntData> index(line, UseDefaultIID());
		InterfacePtr<IScript> prefsScript(QueryPrefsOfLine(data, line));
		if (index == nil || prefsScript == nil)
			return kFailure;
		const int32 at = index->Get();
		if (data->IsPropertyGet())
		{
			InterfacePtr<ILinkCaptionPrefs> prefs(QueryCaptionPrefs(data, prefsScript));
			if (prefs == nil || at < 0 || at >= prefs->GetNumCaptionLines())
				return kFailure;
			const PMString text = (property.Get() == p_KIDMCPBeforeString) ? prefs->GetNthBeforeString(at)
				: (property.Get() == p_KIDMCPAfterString) ? prefs->GetNthAfterString(at) : prefs->GetNthLinkInfoProviderName(at);
			ScriptData value;
			value.SetPMString(text);
			data->AppendReturnData(line, property, value);
			return kSuccess;
		}
		ScriptData value;
		PMString text;
		if (data->ExtractRequestData(property.Get(), value) != kSuccess || value.GetPMString(text) != kSuccess)
			return kFailure;
		const uint32 which = property.Get();
		if (which != p_KIDMCPLinkInfoProviderName && text.CharCount() > kCaptionWordsMax)
			return Refuse("a caption line's words before and after its metadata take 128 characters at most, as InDesign's own caption setup does");
		return EditCaptionPrefs(data, prefsScript, [at, which, text](ILinkCaptionPrefs* p)
		{
			std::vector<Line> lines = LinesOf(p);
			if (at < 0 || at >= static_cast<int32>(lines.size()))
				return;
			if (which == p_KIDMCPBeforeString)
				lines[at].fBefore = text;
			else if (which == p_KIDMCPAfterString)
				lines[at].fAfter = text;
			else
				lines[at].fProvider = text;
			PutLines(p, lines);
		});
	}
};

CREATE_PMINTERFACE(KIDMCPCaptionLinesProvider, kKIDMCPCaptionLinesProviderImpl)

// End, KIDMCPCaptionPrefs.cpp.
