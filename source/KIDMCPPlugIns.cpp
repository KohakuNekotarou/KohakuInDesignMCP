//========================================================================================
//
//  KIDMCPPlugIns.cpp - see KIDMCPPlugIns.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IClassInfo.h"
#include "IContentMgr.h"
#include "IContentMgrAccess.h"
#include "IDataBase.h"
#include "IObjectModel.h"
#include "IPlugInList.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISession.h"
#include "IUIDIterator.h"
#include "ErrorUtils.h"
#include "FileUtils.h"
#include "PluginMetadata.h"
#include "ScriptData.h"

#include "GUID.h"						// DECLARE_GUID - what KIDMCPScriptingDefs.h's CLSIDs need first
#include "KIDMCPID.h"
#include "KIDMCPScriptingDefs.h"		// kesListObjects' arguments
#include "KIDMCPClassNames.h"			// a class's name - a Release build has none to give (2026-11-21)
#include "KIDMCPEnumWords.h"		// EnumOf - a state and an importance as their enumerations' members
#include "KIDMCPPlugIns.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace
{

ScriptData Str(const PMString& given)
{
	PMString text(given);
	text.SetTranslatable(kFalse);
	ScriptData value;
	value.SetPMString(text);
	return value;
}

ScriptData Str(const std::string& utf8)
{
	PMString text;
	text.SetUTF8String(utf8);
	return Str(text);
}

ScriptData Truth(bool16 is)
{
	ScriptData value;
	value.SetBoolean(is ? kTrue : kFalse);		// (bool16 is a short: the constructor would make a number of it)
	return value;
}

/** "21.0" from the two numbers a version is kept as. */
std::string Version(int32 major, int32 minor)
{
	return std::to_string(major) + "." + std::to_string(minor);
}

/** One of InDesign's three error strings for a plug-in, added to what is said when it is not empty - and not said already
	(2026-12-02: a plug-in PluginConfig.txt leaves out read "pluginconfig.txt ... ; pluginconfig.txt ..." - the same words twice). */
void AddError(std::string& said, const PMString* error)
{
	if (error == nil || error->IsEmpty())
		return;
	const std::string words = error->GetUTF8String();
	if (said == words || said.find(words + "; ") == 0 || said.find("; " + words) != std::string::npos)
		return;
	said += said.empty() ? "" : "; ";
	said += words;
}

// ---- document.kesObjectCounts / kesListObjects (2026-11-21) ----

ScriptData Int(int32 n)
{
	ScriptData value;
	value.SetInt32(n);
	return value;
}

std::string Utf8(PMString text)
{
	text.SetTranslatable(kFalse);
	return text.GetUTF8String();
}

/** Two plug-in names alike but for the case of their ASCII letters ("SPLINE.RPLN", "Spline.rpln"). */
bool SameName(const std::string& a, const std::string& b)
{
	if (a.size() != b.size())
		return false;
	for (size_t i = 0; i < a.size(); ++i)
	{
		const unsigned char x = static_cast<unsigned char>(a[i]), y = static_cast<unsigned char>(b[i]);
		if (x != y && !(x < 0x80 && y < 0x80 && std::tolower(x) == std::tolower(y)))
			return false;
	}
	return true;
}

/** A class as kesObjectCounts names it: the boss's name (KIDMCPClassNames), or "0x" and its number in hex. */
std::string ClassWord(uint32 cls)
{
	const char* const name = KIDMCPClassNames::Find(cls);
	if (name != nil)
		return name;
	char hex[16];
	std::snprintf(hex, sizeof(hex), "0x%x", cls);
	return hex;
}

/** A whole number however it came - an int32, an int64 (Python's), a real with nothing after the point (ExtendScript's). */
bool WholeNumber(const ScriptData& given, int64& out)
{
	int64 big = 0;
	if (given.GetType() == ScriptData::s_longlongint && given.GetInt64(&big) == kSuccess)
	{
		out = big;
		return true;
	}
	PMReal real = 0.0;
	if (given.GetType() == ScriptData::s_double && given.GetPMReal(&real) == kSuccess)
	{
		const double v = ::ToDouble(real);
		if (v != std::floor(v) || v < -9.0e15 || v > 9.0e15)
			return false;
		out = static_cast<int64>(v);
		return true;
	}
	int32 narrow = 0;		// (not "small": a Windows header makes that a macro for char)
	if (given.GetType() != ScriptData::s_string && given.GetInt32(&narrow) == kSuccess)
	{
		out = narrow;
		return true;
	}
	return false;
}

/** The global error left as it was found when that was none: the content manager asked for a class it holds no record of may
	set one (a probe put it back after every walk, 2026-11-21) - and a script's request standing on one
	ends in a failure the script never caused. */
class KeepNoGlobalError
{
public:
	KeepNoGlobalError() : fWasNone(ErrorUtils::PMGetGlobalErrorCode() == kSuccess) {}
	~KeepNoGlobalError()
	{
		if (fWasNone && ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
	}
private:
	const bool fWasNone;
};

/** Who owns a class: the document's content manager first - its record, the names kesPlugInsWithData gives, and whether the
	plug-in is missing here - else the object model's (the running plug-in that supplies the boss: IClassInfo::GetOwnerComponent,
	IPlugInList's name - MEASURED 2026-11-21: the same id and the same name for each of the 77 classes both knew; the content
	manager knew no owner of kContentMgrBoss, itself). Each class asked once. */
class Owners
{
public:
	struct Owner
	{
		std::string	fName;				///< "" when neither knows
		bool		fMissing = false;	///< the content manager's word: not running here
	};

	explicit Owners(IContentMgr* content)
		: fContent(content), fModel(::GetObjectModelInstance()), fList(GetExecutionContextSession(), IID_IPLUGINLIST) {}

	const Owner& Of(ClassID cls)
	{
		const std::map<uint32, Owner>::const_iterator known = fKnown.find(cls.Get());
		if (known != fKnown.end())
			return known->second;
		Owner owner;
		PluginID plugin = kInvalidPlugin;
		IContentMgr::PluginInfo info;
		if (fContent != nil && fContent->GetPluginForClass(cls, plugin) == kSuccess && plugin != kInvalidPlugin
			&& fContent->GetPluginInfo(plugin, &info))
		{
			owner.fName = Utf8(info.fPluginName);
			owner.fMissing = info.fIsMissing != kFalse;
		}
		else if (fModel != nil && fList != nil)
		{
			InterfacePtr<IClassInfo> classInfo(fModel->QueryClassInfo(cls));
			const PluginID supplier = (classInfo != nil) ? classInfo->GetOwnerComponent() : kInvalidPlugin;
			if (supplier != kInvalidPlugin)
				owner.fName = Utf8(fList->GetPluginName(supplier));
		}
		return fKnown[cls.Get()] = owner;
	}

	/** A plug-in InDesign knows by this name - one loaded or not (IPlugInList), or one the document's content manager records. */
	bool Known(const std::string& name) const
	{
		const int32 count = (fList != nil) ? fList->GetPluginCount() : 0;
		for (int32 i = 0; i < count; ++i)
			if (SameName(Utf8(fList->GetPluginName(fList->GetNthPlugin(i))), name))
				return true;
		if (fContent == nil)
			return false;
		IContentMgr::PluginInfo info;
		const int32 recorded = fContent->GetPluginCount();
		int32 walked = 0;
		for (PluginID id = fContent->GetFirstPlugin(&info); id != kInvalidPlugin && walked < recorded; id = fContent->GetNextPlugin(id, &info), ++walked)
			if (SameName(Utf8(info.fPluginName), name))
				return true;
		return false;
	}

private:
	IContentMgr*					fContent;
	IObjectModel*					fModel;
	InterfacePtr<const IPlugInList>	fList;
	std::map<uint32, Owner>			fKnown;
};

}	// namespace


/* All
*/
void KIDMCPPlugIns::All(ScriptData& out)
{
	ScriptListData all;
	InterfacePtr<const IPlugInList> list(GetExecutionContextSession(), IID_IPLUGINLIST);
	const int32 count = (list != nil) ? list->GetPluginCount() : 0;
	for (int32 i = 0; i < count; ++i)
	{
		const PluginID id = list->GetNthPlugin(i);

		// The version as InDesign shows it (2.0.0, 21.0.2.2) where the plug-in has one; its two numbers otherwise.
		int32 major = 0, minor = 0;
		list->GetVersionNumber(id, major, minor);
		const PMString* const shown = list->GetAUMVersionString(id);
		const std::string version = (shown != nil && !shown->IsEmpty()) ? shown->GetUTF8String() : Version(major, minor);

		IDFile path;
		const PMString file = list->GetPathName(id, &path) ? FileUtils::SysFileToPMString(path) : PMString();

		// The state, KesPlugInState's member; InDesign's words on why it is not loaded, the row's sixth value (2026-11-16 - until
		// then they followed the state's word, "failed: ...", which an enumeration cannot hold).
		std::string state, errors;
		if (list->IsLoaded(id))
			state = "loaded";
		else
		{
			if (!list->MatchCurrentProduct(id))
				state = "not for this product";
			else if (!list->MatchCurrentFeatureSet(id))
				state = "not for this feature set";
			else
				state = list->LoadFailed(id) ? "failed" : "not loaded";
			AddError(errors, list->GetErrorString(id));
			AddError(errors, list->GetRuntimeErrorString(id));
			AddError(errors, list->GetRegistrationErrorString(id));
		}

		const PluginMetadata* const meta = list->GetPluginMetadata(id);

		// A PLUG-IN PluginConfig.txt LEAVES OUT IS IN THIS LIST WITH NO NAME (2026-12-02; measured 2026-11-25 - KIDMCPPlugInManager's
		//  Entries): named from its file, in capitals, as InDesign names the rest - its row had come with "" for a name.
		std::string name = Utf8(list->GetPluginName(id));
		if (name.empty() && !file.IsEmpty())
		{
			const std::string whole = file.GetUTF8String();
			const size_t slash = whole.find_last_of("\\/");
			name = (slash == std::string::npos) ? whole : whole.substr(slash + 1);
			for (size_t c = 0; c < name.size(); ++c)
				if (name[c] >= 'a' && name[c] <= 'z')
					name[c] = static_cast<char>(name[c] - 'a' + 'A');
		}

		ScriptListData one;
		one.push_back(Str(name));
		one.push_back(Str(version));
		one.push_back(Str(file));
		one.push_back(KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kPlugInState, state));
		one.push_back(Str(meta != nil ? meta->GetCompanyName() : PMString()));
		one.push_back(Str(errors));
		all.push_back(ScriptData(one));
	}
	out = ScriptData(all);
}


/* WithData
*/
bool KIDMCPPlugIns::WithData(IScript* document, ScriptData& out, std::string& why)
{
	InterfacePtr<IContentMgrAccess> access(document, UseDefaultIID());
	InterfacePtr<IContentMgr> content(access != nil ? access->QueryContentMgr() : nil);
	if (content == nil)
	{
		why = "the document's record of the plug-ins that wrote into it could not be read";
		return false;
	}

	ScriptListData all;
	IContentMgr::PluginInfo info;
	// (No more steps than there are plug-ins: GetNextPlugin is trusted to end, and not to be the only thing that ends this.)
	const int32 count = content->GetPluginCount();
	int32 walked = 0;
	for (PluginID id = content->GetFirstPlugin(&info); id != kInvalidPlugin && walked < count; id = content->GetNextPlugin(id, &info), ++walked)
	{
		const char* importance = "default";
		if (info.fPriority == ITagRegistry::kCritical)
			importance = "critical";
		else if (info.fPriority == ITagRegistry::kIgnore)
			importance = "ignore";

		ScriptListData one;
		one.push_back(Str(info.fPluginName));
		one.push_back(Str(Version(info.fDocMajorVersion, info.fDocMinorVersion)));
		one.push_back(Truth(info.fIsMissing));
		one.push_back(KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kPlugInImportance, importance));	// KesPlugInImportance's member (2026-11-16)
		one.push_back(Str(info.fMetadata.GetCompanyName()));
		all.push_back(ScriptData(one));
	}
	out = ScriptData(all);
	return true;
}


/* ObjectCounts
*/
bool KIDMCPPlugIns::ObjectCounts(IScript* document, ScriptData& out, std::string& why)
{
	IDataBase* const db = (document != nil) ? ::GetDataBase(document) : nil;
	if (db == nil)
	{
		why = "the document's database could not be had";
		return false;
	}
	InterfacePtr<IContentMgrAccess> access(document, UseDefaultIID());
	InterfacePtr<IContentMgr> content(access != nil ? access->QueryContentMgr() : nil);
	KeepNoGlobalError keep;

	// Every live object's class: GetClass reads the database's own table - no object is made, nothing is read from the file.
	std::map<uint32, int32> counts;
	IUIDIterator* iterator = db->NewUIDIterator(kFalse);
	if (iterator == nil)
	{
		why = "the document's database gave no way to walk its objects (IDataBase::NewUIDIterator)";
		return false;
	}
	for (UID uid = iterator->First(); uid != kInvalidUID; uid = iterator->Next())
		++counts[db->GetClass(uid).Get()];
	db->DeleteUIDIterator(&iterator);

	struct Row
	{
		std::string		fClass;
		uint32			fId;
		int32			fCount;
		Owners::Owner	fOwner;
	};
	std::vector<Row> rows;
	Owners owners(content);
	for (std::map<uint32, int32>::const_iterator c = counts.begin(); c != counts.end(); ++c)
	{
		Row row;
		row.fClass = ClassWord(c->first);
		row.fId = c->first;
		row.fCount = c->second;
		row.fOwner = owners.Of(ClassID(c->first));
		rows.push_back(row);
	}
	std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return (a.fCount != b.fCount) ? a.fCount > b.fCount : a.fClass < b.fClass; });

	ScriptListData all;
	for (size_t i = 0; i < rows.size(); ++i)
	{
		ScriptListData one;
		one.push_back(Str(rows[i].fClass));
		one.push_back(Int(static_cast<int32>(rows[i].fId)));
		one.push_back(Int(rows[i].fCount));
		one.push_back(Str(rows[i].fOwner.fName));
		one.push_back(Truth(rows[i].fOwner.fMissing ? kTrue : kFalse));
		all.push_back(ScriptData(one));
	}
	out = ScriptData(all);
	return true;
}


/* ListObjects
*/
ErrorCode KIDMCPPlugIns::ListObjects(const ScriptID& methodID, IScriptRequestData* data, IScript* document, std::string& why)
{
	IDataBase* const db = (document != nil) ? ::GetDataBase(document) : nil;
	if (db == nil || data == nil)
	{
		why = "kesListObjects is a document's - app.activeDocument.kesListObjects(\"kSplineItemBoss\")";
		return kFailure;
	}

	// The kind: a class - its name, or its number (0x6201, or "0x6201" as kesObjectCounts names a class the table lacks) - or a
	// plug-in's name. Left out, or "": every object.
	bool every = true;
	bool byClass = false;
	uint32 wantClass = 0;
	std::string wantPlugIn;
	ScriptData kind;
	if (data->ExtractRequestData(ScriptID(p_KIDMCPListObjectsKind), kind) == kSuccess && !kind.IsEmpty())
	{
		PMString text;
		int64 number = 0;
		if (kind.GetType() == ScriptData::s_string && kind.GetPMString(text) == kSuccess)
		{
			const std::string word = Utf8(text);
			if (!word.empty())
			{
				every = false;
				const bool hex = word.size() > 2 && word.size() <= 10 && word[0] == '0' && (word[1] == 'x' || word[1] == 'X')
								 && word.find_first_not_of("0123456789abcdefABCDEF", 2) == std::string::npos;
				// A number spelt in decimal is a class's number too - no plug-in's name is digits alone.
				const bool decimal = word.size() <= 10 && word.find_first_not_of("0123456789") == std::string::npos;
				if (hex)
				{
					byClass = true;
					wantClass = static_cast<uint32>(std::strtoul(word.c_str() + 2, nullptr, 16));
				}
				else if (decimal)
				{
					byClass = true;
					wantClass = static_cast<uint32>(std::strtoul(word.c_str(), nullptr, 10));
				}
				else if ((wantClass = KIDMCPClassNames::FindByName(word)) != 0)
					byClass = true;
				else
					wantPlugIn = word;
			}
		}
		else if (WholeNumber(kind, number) && number > 0 && number <= 0x7FFFFFFF)
		{
			every = false;
			byClass = true;
			wantClass = static_cast<uint32>(number);
		}
		else
		{
			why = "the kind is a class - its name (\"kSplineItemBoss\") or its number (0x6201) - or a plug-in's name (\"SPLINE.RPLN\"), "
				  "as kesObjectCounts gives them; left out or \"\", every object";
			return kInvalidParameterError;
		}
	}
	bool16 withDeleted = kFalse;
	ScriptData deleted;
	if (data->ExtractRequestData(ScriptID(p_KIDMCPListObjectsIncludeDeleted), deleted) == kSuccess && !deleted.IsEmpty()
		&& deleted.GetBoolean(&withDeleted) != kSuccess)
	{
		why = "includeDeleted is true or false";
		return kInvalidParameterError;
	}

	InterfacePtr<IContentMgrAccess> access(document, UseDefaultIID());
	InterfacePtr<IContentMgr> content(access != nil ? access->QueryContentMgr() : nil);
	KeepNoGlobalError keep;
	Owners owners(content);
	// A name no class and no plug-in has is said - a misspelt kind would otherwise answer "none of them".
	if (!every && !byClass && !owners.Known(wantPlugIn))
	{
		why = "no class or plug-in is called \"" + wantPlugIn + "\" - a class is named as kesObjectCounts names it (kSplineItemBoss), "
			  "a plug-in as there or as app.kesPlugIns does (SPLINE.RPLN)";
		return kInvalidParameterError;
	}

	struct Row
	{
		uint32	fId;
		uint32	fClass;
		bool	fDeleted;
	};
	std::vector<Row> rows;
	IUIDIterator* iterator = db->NewUIDIterator(withDeleted ? kTrue : kFalse);
	if (iterator == nil)
	{
		why = "the document's database gave no way to walk its objects (IDataBase::NewUIDIterator)";
		return kFailure;
	}
	for (UID uid = iterator->First(); uid != kInvalidUID; uid = iterator->Next())
	{
		// A deleted one has no class to match a kind by (GetClass answers kInvalidClass): only "every object" lists it.
		if (withDeleted && !db->IsValidUID(uid))
		{
			if (every)
				rows.push_back(Row{ uid.Get(), 0, true });
			continue;
		}
		const ClassID cls = db->GetClass(uid);
		if (!every && (byClass ? cls.Get() != wantClass : !SameName(owners.Of(cls).fName, wantPlugIn)))
			continue;
		rows.push_back(Row{ uid.Get(), cls.Get(), false });
	}
	db->DeleteUIDIterator(&iterator);

	if (rows.size() > kMaxObjectRows)
	{
		why = std::to_string(rows.size()) + " objects are asked for - more than the " + std::to_string(kMaxObjectRows)
			  + " a script takes in one answer: give a kind - one class or one plug-in (kesObjectCounts gives each class's count)";
		return kFailure;
	}
	std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.fId < b.fId; });

	ScriptListData all;
	for (size_t i = 0; i < rows.size(); ++i)
	{
		ScriptListData one;
		one.push_back(Int(static_cast<int32>(rows[i].fId)));
		one.push_back(Str(rows[i].fDeleted ? std::string() : ClassWord(rows[i].fClass)));
		one.push_back(Str(rows[i].fDeleted ? std::string() : owners.Of(ClassID(rows[i].fClass)).fName));
		all.push_back(ScriptData(one));
	}
	data->AppendReturnData(document, methodID, ScriptData(all));
	return kSuccess;
}

// End, KIDMCPPlugIns.cpp.
