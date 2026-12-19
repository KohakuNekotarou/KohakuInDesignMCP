//========================================================================================
//
//  KIDMCPPlugInManager.cpp - see KIDMCPPlugInManager.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IApplication.h"
#include "IClassInfo.h"
#include "IK2ServiceRegistry.h"
#include "IObjectModel.h"
#include "IPlugInList.h"
#include "IScript.h"
#include "IScriptInfoManager.h"
#include "IScriptManager.h"
#include "IScriptRequestData.h"
#include "IScriptUtils.h"
#include "IScriptVersionInfo.h"
#include "ISession.h"
#include "FileUtils.h"
#include "JavaScriptID.h"			// kJavaScriptMgrBoss - the names a script spells, whoever asks
#include "PMString.h"
#include "ScriptData.h"
#include "ScriptInfo.h"
#include "Utils.h"
#include "WideString.h"

#include "GUID.h"					// DECLARE_GUID - what KIDMCPScriptingDefs.h's CLSIDs need first
#include "IKIDMCPActionQuery.h"		// UiByPlugIn - the menu items and panels, read by the UI half
#include "KIDMCPClassNames.h"		// a persistent boss's name (a Release InDesign gives none)
#include "KIDMCPDiag.h"				// the test build's switch plugcfg-path
#include "KIDMCPEnumWords.h"		// KesPlugInKind's members
#include "KIDMCPID.h"
#include "KIDMCPPlugInManager.h"
#include "KIDMCPRust.h"				// the answers of rust/kid-plugcfg and kid-tables
#include "KIDMCPScriptingDefs.h"
#include "kid/kid_plugcfg.h"
#include "kid/kid_tables.h"

#include <windows.h>				// the disk walk and the program's own folder

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{

// ---- words and paths

std::string Utf8(PMString text)
{
	text.SetTranslatable(kFalse);
	return text.GetUTF8String();
}

std::wstring Wide(const std::string& utf8)
{
	if (utf8.empty())
		return std::wstring();
	const int need = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
	std::wstring out(need > 0 ? static_cast<size_t>(need) : 0, L'\0');
	if (need > 0)
		::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &out[0], need);
	return out;
}

std::string Narrow(const std::wstring& wide)
{
	if (wide.empty())
		return std::string();
	const int need = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
	std::string out(need > 0 ? static_cast<size_t>(need) : 0, '\0');
	if (need > 0)
		::WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), &out[0], need, nullptr, nullptr);
	return out;
}

std::wstring PathOf(const IDFile& file)
{
	const WideString wide(FileUtils::SysFileToPMString(file));
	int32 count = 0;
	const UTF16TextChar* units = wide.GrabUTF16Buffer(&count);
	return (units != nil && count > 0) ? std::wstring(reinterpret_cast<const wchar_t*>(units), static_cast<size_t>(count)) : std::wstring();
}

/** A path as compared: no quotes, / as \, ASCII letters in one case - as InDesign reads a line of PluginConfig.txt. */
std::string Key(const std::string& path)
{
	std::string k;
	for (char c : path)
	{
		if (c == '"')
			continue;
		k += (c == '/') ? '\\' : ((c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c);
	}
	const size_t from = k.find_first_not_of(' '), to = k.find_last_not_of(' ');
	return (from == std::string::npos) ? std::string() : k.substr(from, to - from + 1);
}

std::string Upper(std::string s)
{
	for (char& c : s)
		if (c >= 'a' && c <= 'z')
			c = static_cast<char>(c - 'a' + 'A');
	return s;
}

std::string LeafOf(const std::string& path)
{
	const size_t slash = path.find_last_of("\\/");
	return (slash == std::string::npos) ? path : path.substr(slash + 1);
}

std::string ExtensionOf(const std::string& path)
{
	const std::string leaf = LeafOf(path);
	const size_t dot = leaf.find_last_of('.');
	return (dot == std::string::npos) ? std::string() : Key(leaf.substr(dot));
}

/** Text 0..n of a Rust answer split into lines (a list of paths, one a line). */
std::vector<std::string> Lines(const std::string& text)
{
	std::vector<std::string> out;
	size_t from = 0;
	while (from <= text.size() && !text.empty())
	{
		const size_t end = text.find('\n', from);
		const std::string line = text.substr(from, end == std::string::npos ? std::string::npos : end - from);
		if (!line.empty())
			out.push_back(line);
		if (end == std::string::npos)
			break;
		from = end + 1;
	}
	return out;
}

ScriptData Str(const std::string& utf8)
{
	PMString text;
	text.SetUTF8String(utf8);
	text.SetTranslatable(kFalse);
	ScriptData value;
	value.SetPMString(text);
	return value;
}

ScriptData Truth(bool is)
{
	ScriptData value;
	value.SetBoolean(is ? kTrue : kFalse);
	return value;
}

// ---- the files

/** The folder InDesign keeps its user preferences in (InDesign Defaults is there), with no backslash at its end. */
std::wstring PrefsFolder()
{
	IDFile folder;
	if (!FileUtils::GetAppRoamingDataFolder(&folder, PMString()))
		return std::wstring();
	std::wstring path = PathOf(folder);
	while (!path.empty() && path[path.size() - 1] == L'\\')
		path.erase(path.size() - 1);
	return path;
}

/** PluginConfig.txt as InDesign reads it - or, in a test build while the switch plugcfg-path holds a path, that file. */
std::wstring ConfigPath()
{
	const std::wstring folder = PrefsFolder();
	return folder.empty() ? std::wstring() : folder + L"\\PluginConfig.txt";
}

std::wstring FolderOf(const std::wstring& path)
{
	const size_t slash = path.find_last_of(L"\\/");
	return (slash == std::wstring::npos) ? std::wstring() : path.substr(0, slash);
}

/** A file's bytes; false when it is not there (or cannot be read - said by `unreadable`). */
bool ReadFile(const std::wstring& path, std::string& bytes, bool& unreadable)
{
	bytes.clear();
	unreadable = false;
	if (::GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
		return false;
	FILE* f = nullptr;
	if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || f == nullptr)
	{
		unreadable = true;
		return false;
	}
	char buffer[16384];
	size_t got = 0;
	while ((got = fread(buffer, 1, sizeof(buffer), f)) > 0)
		bytes.append(buffer, got);
	fclose(f);
	return true;
}

/** Every plug-in file under folder (.apln, .rpln, .pln), its sub-folders too, down to a few levels. */
void Walk(const std::wstring& folder, int depth, std::vector<std::wstring>& found)
{
	if (folder.empty() || depth > 5)
		return;
	WIN32_FIND_DATAW data;
	HANDLE h = ::FindFirstFileW((folder + L"\\*").c_str(), &data);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do
	{
		const std::wstring name(data.cFileName);
		if (name == L"." || name == L"..")
			continue;
		const std::wstring path = folder + L"\\" + name;
		if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
		{
			// A plug-in's resources stand in a folder beside it ("(GenAI Resources)") - nothing to find in there.
			if (!(name.size() > 2 && name[0] == L'(' && name[name.size() - 1] == L')'))
				Walk(path, depth + 1, found);
			continue;
		}
		const std::string ext = ExtensionOf(Narrow(name));
		if (ext == ".apln" || ext == ".rpln" || ext == ".pln")
			found.push_back(path);
	} while (::FindNextFileW(h, &data));
	::FindClose(h);
}

std::wstring AppFolder()
{
	wchar_t path[MAX_PATH * 2] = { 0 };
	const DWORD n = ::GetModuleFileNameW(nullptr, path, MAX_PATH * 2);
	return (n == 0) ? std::wstring() : FolderOf(std::wstring(path, n));
}

// ---- what each plug-in is

enum class Kind { kRequired, kAdobe, kOther, kThis };

const char* KindWord(Kind k)
{
	switch (k)
	{
		case Kind::kRequired: return "required";
		case Kind::kAdobe: return "adobe";
		case Kind::kOther: return "other";
		default: return "this";
	}
}

struct Entry
{
	std::string	fName;				///< as InDesign names it when loaded (GENAI.APLN), else the file's name in capitals
	std::string	fPath;				///< its full path (UTF-8) - "" for one InDesign lists with no file (ObjectModel.dll)
	Kind		fKind = Kind::kOther;
	bool		fLoaded = false;		///< in this run
	bool		fNextStart = true;		///< PluginConfig.txt does not leave it out
	PluginID	fID = kInvalidPlugin;	///< InDesign's id, while it is in InDesign's list
};

struct Config
{
	std::wstring				fPath;
	bool						fThere = false;
	bool						fUnreadable = false;
	std::string					fText;
	std::set<std::string>		fExcluded;			///< keys
	std::vector<std::string>	fPathFolders;
};

Config ReadConfig()
{
	Config c;
	c.fPath = ConfigPath();
	if (c.fPath.empty())
		return c;
	c.fThere = ReadFile(c.fPath, c.fText, c.fUnreadable);
	KIDMCPRust::Answer excluded(::kid_plugcfg_excluded(KIDMCPRust::Bytes(c.fText), c.fText.size()));
	for (const std::string& p : Lines(excluded.Text(0)))
		c.fExcluded.insert(Key(p));
	KIDMCPRust::Answer folders(::kid_plugcfg_path_folders(KIDMCPRust::Bytes(c.fText), c.fText.size()));
	c.fPathFolders = Lines(folders.Text(0));
	return c;
}

Kind KindOfFile(const std::string& path)
{
	const std::string ext = ExtensionOf(path);
	if (ext == ".apln")
		return Kind::kAdobe;
	if (ext == ".pln")
		return Kind::kOther;
	return Kind::kRequired;		// .rpln, and what InDesign lists that is no plug-in file of these (ObjectModel.dll)
}

/** Every plug-in: InDesign's list, then the files on disk it does not hold (those left out), then the lines of the file that
	name a file no longer there. */
std::vector<Entry> Entries(const Config& config)
{
	std::vector<Entry> all;
	std::map<std::string, size_t> byKey;
	InterfacePtr<const IPlugInList> list(GetExecutionContextSession(), IID_IPLUGINLIST);
	const int32 count = (list != nil) ? list->GetPluginCount() : 0;
	for (int32 i = 0; i < count; ++i)
	{
		Entry e;
		e.fID = list->GetNthPlugin(i);
		e.fName = Utf8(list->GetPluginName(e.fID));
		IDFile file;
		if (list->GetPathName(e.fID, &file))
			e.fPath = Narrow(PathOf(file));
		// A PLUG-IN PluginConfig.txt LEAVES OUT STAYS IN THIS LIST WITH NO NAME (measured 2026-11-25 after a start with a test plug-in
		//  left out: GetPluginName "", its path kept, not loaded - found by its path, it had looked "gone" when looked for by name):
		//  it is named from its file, as InDesign names the rest (in capitals).
		if (e.fName.empty() && !e.fPath.empty())
			e.fName = Upper(LeafOf(e.fPath));
		e.fLoaded = list->IsLoaded(e.fID) != kFalse;
		// KIDMCP's two: the model half by its id; the UI half by its file name, the model's with "UI" (its ids are the UI band's,
		// a header the model does not include - KIDMCPBoundaryID.h). Built from kKIDMCPFileName, not written out: on the rename
		// of 2026-12-18 a name written out in capitals was missed, and the UI half came back OTHER.
		static const std::string kUiFile = Upper(std::string(kKIDMCPFileName) + "UI.pln");
		const bool self = e.fID == kKIDMCPPluginID || Upper(e.fName) == kUiFile;
		e.fKind = self ? Kind::kThis : KindOfFile(e.fPath.empty() ? e.fName : e.fPath);
		if (!e.fPath.empty())
			byKey[Key(e.fPath)] = all.size();
		all.push_back(e);
	}

	std::vector<std::wstring> files;
	const std::wstring app = AppFolder();
	Walk(app + L"\\Plug-Ins", 0, files);
	Walk(app + L"\\Required", 0, files);
	for (const std::string& folder : config.fPathFolders)
		Walk(Wide(folder), 0, files);
	for (const std::wstring& wide : files)
	{
		const std::string path = Narrow(wide);
		if (byKey.count(Key(path)) != 0)
			continue;
		Entry e;
		e.fPath = path;
		e.fName = Upper(LeafOf(path));
		e.fKind = KindOfFile(path);
		byKey[Key(path)] = all.size();
		all.push_back(e);
	}
	for (const std::string& key : config.fExcluded)
	{
		if (byKey.count(key) != 0)
			continue;
		Entry e;
		e.fPath = key;			// the line as it stands - its file is not there
		e.fName = Upper(LeafOf(key));
		e.fKind = KindOfFile(key);
		byKey[key] = all.size();
		all.push_back(e);
	}
	// (KIDMCP's two found on disk only - a second copy elsewhere - are not this run's: their kind is read from the file.)
	for (Entry& e : all)
	{
		const std::string key = Key(e.fPath);
		e.fNextStart = key.empty() || config.fExcluded.count(key) == 0;
	}
	return all;
}

/** The entry a caller names: its name in any case, its full path, or its file's name. */
const Entry* Find(const std::vector<Entry>& all, const std::string& given)
{
	const std::string key = Key(given), upper = Upper(given);
	for (const Entry& e : all)
		if (Upper(e.fName) == upper || (!e.fPath.empty() && Key(e.fPath) == key))
			return &e;
	for (const Entry& e : all)
		if (!e.fPath.empty() && Upper(LeafOf(e.fPath)) == upper)
			return &e;
	return nullptr;
}

// ---- what each plug-in does

struct Roles
{
	int32 fClasses = 0;
	std::map<std::string, int32> fKept;		///< a persistent add-in: the boss it is added to -> how many interfaces
	int32 fAddIns = 0;
	std::vector<std::string> fMenus, fPanels, fScript;
	int32 fScriptCount = 0;
	std::vector<uint32> fServices;			///< one entry per provider
	std::vector<uint32> fNeeds;
};

/** What every plug-in does, read once: the object model's classes and what each plug-in adds to another's, the services, the
	scripting DOM, the dependencies - and the UI half's menu items and panels. */
std::map<uint32, Roles> ReadRoles(bool withNames, uint32 only, bool& uiRead)
{
	std::map<uint32, Roles> roles;
	IObjectModel* const model = ::GetObjectModelInstance();
	if (model == nil)
		return roles;
	auto OwnerOf = [model](ClassID cls) -> uint32 {
		InterfacePtr<IClassInfo> info(model->QueryClassInfo(cls));
		return info != nil ? info->GetOwnerComponent().Get() : kInvalidPlugin.Get();
	};
	auto Wanted = [only](uint32 id) { return only == kInvalidPlugin.Get() || only == id; };

	// The classes, and the implementations a plug-in adds to another plug-in's class (and whether they are kept).
	const uint32 classes = model->CountClasses();
	for (uint32 c = 0; c < classes; ++c)
	{
		const ClassID cls = model->GetClassID(c);
		InterfacePtr<IClassInfo> info(model->QueryClassInfo(cls));
		if (info == nil)
			continue;
		const uint32 owner = info->GetOwnerComponent().Get();
		if (Wanted(owner))
			++roles[owner].fClasses;
		const int32 faces = info->CountInterfaces();
		for (int32 f = 0; f < faces; ++f)
		{
			const ImplementationID impl = info->GetImplementationByIndex(f);
			// WHO ADDED THIS INTERFACE (2026-12-02): IClassInfo::GetOwnerComponent(its IID) - "the plug-in that added the
			//  interface into the boss" - where IObjectModel::GetOwner (for internal use only) asked the same of the
			//  implementation. KIDMCP goes to the Exchange.
			const uint32 implOwner = info->GetOwnerComponent(info->GetInterface(f)).Get();
			if (implOwner == kInvalidPlugin.Get() || implOwner == owner || !Wanted(implOwner))
				continue;
			Roles& r = roles[implOwner];
			++r.fAddIns;
			// Kept in documents or not = whether a ReadWrite function is registered for the implementation; the function is never
			// called. ReadWriteObject is marked "Obsolete" in IObjectModel.h, and nothing else there or on IClassInfo answers this:
			// QueryReadWrite stands outside that header's internal-use part, so it stays for this one question (the 2026-12-12 audit).
			// It would load a plug-in not loaded yet (its own comment): InDesign 21.0.2 has every usable plug-in loaded once it is up,
			// and the list loaded none (measured that day right after a start - 251 loaded before and after).
			const ReadWriteObject rw = model->QueryReadWrite(impl);
			if (rw.GetReadWrite() != nil)
			{
				model->ReleaseReadWrite(rw);
				++r.fKept[KIDMCPClassNames::Word(cls.Get())];
			}
		}
	}

	// The services: each provider's class's owner.
	InterfacePtr<IK2ServiceRegistry> registry(GetExecutionContextSession(), UseDefaultIID());
	if (registry != nil)
	{
		// THE SERVICES ARE ASKED ONE BY ONE (2026-12-02): IK2ServiceRegistry::GetRegisteredServiceIDs is for internal use only,
		//  so the IDs come from the table of those InDesign 20.5 registered (kid_service_id_at - its Debug build's dump); a
		//  service only a newer InDesign, or a plug-in of its own, registers is not counted.
		const int known = ::kid_service_id_count();
		for (int n = 0; n < known; ++n)
		{
			const ServiceID service(::kid_service_id_at(n));
			const int32 providers = registry->GetServiceProviderCount(service);
			for (int32 k = 0; k < providers; ++k)
			{
				const uint32 owner = OwnerOf(registry->GetNthServiceProviderID(service, k));
				if (Wanted(owner))
					roles[owner].fServices.push_back(service.Get());
			}
		}
	}

	// The scripting DOM, as ExtendScript spells it: the objects a plug-in defines, the properties and methods it provides.
	Utils<IScriptUtils> scriptUtils;
	InterfacePtr<IScriptManager> js(scriptUtils.Exists() ? scriptUtils->QueryScriptManager(kJavaScriptMgrBoss) : nil);
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IScriptVersionInfo> versions(app, UseDefaultIID());
	if (js != nil && versions != nil)
	{
		const ScriptInfo::RequestContext context(js, versions->GetCurrentScriptDOMVersion(), PMLocaleId());
		InterfacePtr<IScriptInfoManager> info(scriptUtils->QueryScriptInfoManager(context));
		if (info != nil)
		{
			for (ScriptInfo::ObjectElementIterator it = info->Objects(); it.current() != it.end(); ++it)
			{
				const ScriptInfo::ObjectScriptElement* object = it;
				if (object == nil)
					continue;
				// (Through the base, as KIDMCPDom's FormattedName asks: the object's own GetFormattedName is private.)
				const ScriptInfo::BaseScriptInfo* const base = object;
				const std::string objectName = Utf8(base->GetFormattedName(context, kObjectElement));
				const uint32 definedBy = object->GetPluginID().Get();
				if (Wanted(definedBy))
				{
					Roles& r = roles[definedBy];
					++r.fScriptCount;
					if (withNames)
						r.fScript.push_back("object " + objectName);
				}
				for (ScriptInfo::PropertyProviderIterator p = object->Properties(kFalse); p.current() != p.end(); ++p)
				{
					if (p->Element() == nil)
						continue;
					const uint32 by = OwnerOf(p->GetProvider());
					if (!Wanted(by))
						continue;
					Roles& r = roles[by];
					++r.fScriptCount;
					if (withNames)
						r.fScript.push_back(objectName + "." + Utf8(p->Element()->GetFormattedName(context, kPropertyElement)));
				}
				for (ScriptInfo::MethodProviderIterator m = object->Methods(kFalse); m.current() != m.end(); ++m)
				{
					if (m->Element() == nil)
						continue;
					const uint32 by = OwnerOf(m->GetProvider());
					if (!Wanted(by))
						continue;
					Roles& r = roles[by];
					++r.fScriptCount;
					if (withNames)
						r.fScript.push_back(objectName + "." + Utf8(m->Element()->GetFormattedName(context, kMethodElement)) + "()");
				}
			}
		}
	}

	// What each plug-in needs.
	InterfacePtr<const IPlugInList> list(GetExecutionContextSession(), IID_IPLUGINLIST);
	const int32 count = (list != nil) ? list->GetPluginCount() : 0;
	for (int32 i = 0; i < count; ++i)
	{
		const PluginID id = list->GetNthPlugin(i);
		if (!Wanted(id.Get()))
			continue;
		const DependencyList* deps = list->GetDependentInfo(id);
		for (int32 k = 0; deps != nil; ++k)
		{
			const PluginID d = list->GetNthComponent(deps, k);
			if (d == kInvalidPlugin)
				break;
			roles[id.Get()].fNeeds.push_back(d.Get());
		}
	}

	// The menu items and panels: the UI half's (nil - a background thread or no UI half - leaves them unread, and says so).
	uiRead = false;
	InterfacePtr<IKIDMCPActionQuery> ui(GetExecutionContextSession(), UseDefaultIID());
	std::vector<std::pair<uint32, std::string>> menus, panels;
	if (ui != nil && ui->UiByPlugIn(menus, panels))
	{
		uiRead = true;
		for (const auto& m : menus)
			if (Wanted(m.first))
				roles[m.first].fMenus.push_back(m.second);
		for (const auto& p : panels)
			if (Wanted(p.first))
				roles[p.first].fPanels.push_back(p.second);
	}
	return roles;
}

std::string ServiceWords(uint32 sid)
{
	const char* name = ::kid_service_name(sid);
	const char* words = ::kid_service_words(sid);
	char hex[16];
	std::snprintf(hex, sizeof(hex), "0x%x", sid);
	if (name == nullptr)
		return std::string(hex);
	return words != nullptr ? std::string(name) + ": " + words : std::string(name);
}

/** What a loaded plug-in does, in a line. */
std::string Summary(const Entry& e, const Roles* r, bool uiRead)
{
	std::string s;
	if (!e.fNextStart && e.fLoaded)
		s = "[!] loaded now though PluginConfig.txt leaves it out - turned off since InDesign started, or loaded by the startup warning's Approve. ";
	if (!e.fLoaded)
	{
		if (!e.fNextStart)
			return s + "off: left out by PluginConfig.txt - what it does is read while it is loaded";
		if (e.fID == kInvalidPlugin)
			return s + "not in this run's list - what it does is read while it is loaded";
		return s + "not loaded now - what it does is read while it is loaded";
	}
	if (r == nullptr)
		return s + "nothing it does was found";
	std::vector<std::string> parts;
	if (!r->fMenus.empty())
		parts.push_back("menu items " + std::to_string(r->fMenus.size()));
	if (!r->fPanels.empty())
	{
		// ONE LINE: the names joined by ", " - joined by line ends, they ran into the next row of a list that shows this summary.
		std::string names;
		for (size_t i = 0; i < r->fPanels.size(); ++i)
			names += (i ? ", " : "") + r->fPanels[i];
		parts.push_back(std::string("panels ") + std::to_string(r->fPanels.size()) + (r->fPanels.size() <= 2 ? " (" + names + ")" : ""));
	}
	if (!uiRead)
		parts.push_back("menu items and panels not read (no UI half here)");
	if (r->fScriptCount > 0)
		parts.push_back("scripting " + std::to_string(r->fScriptCount));
	if (!r->fKept.empty())
		parts.push_back("keeps data of its own on " + std::to_string(r->fKept.size()) + " kind(s) of object");
	std::set<std::string> said;
	for (uint32 sid : r->fServices)
	{
		const char* words = ::kid_service_words(sid);
		if (words != nullptr && said.size() < 3 && said.insert(words).second)
			parts.push_back(words);
	}
	if (parts.empty())
		parts.push_back(std::to_string(r->fClasses) + " class(es), nothing more of its own found");
	for (size_t i = 0; i < parts.size(); ++i)
		s += (i ? ", " : "") + parts[i];
	return s;
}

std::string NameOfId(uint32 id, const std::vector<Entry>& all)
{
	for (const Entry& e : all)
		if (e.fID.Get() == id)
			return e.fName;
	char hex[16];
	std::snprintf(hex, sizeof(hex), "0x%x", id);
	return hex;
}

}	// namespace


/* List
*/
void KIDMCPPlugInManager::List(ScriptData& out)
{
	const Config config = ReadConfig();
	const std::vector<Entry> all = Entries(config);
	bool uiRead = false;
	const std::map<uint32, Roles> roles = ReadRoles(false, kInvalidPlugin.Get(), uiRead);
	ScriptListData rows;
	for (const Entry& e : all)
	{
		const std::map<uint32, Roles>::const_iterator r = roles.find(e.fID.Get());
		ScriptListData one;
		one.push_back(Str(e.fName));
		one.push_back(Str(e.fPath));
		one.push_back(KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kPlugInKind, KindWord(e.fKind)));
		one.push_back(Truth(e.fNextStart));
		one.push_back(Truth(e.fLoaded));
		one.push_back(Str(Summary(e, (e.fID != kInvalidPlugin && r != roles.end()) ? &r->second : nullptr, uiRead)));
		rows.push_back(ScriptData(one));
	}
	out = ScriptData(rows);
}


/* Details
*/
ErrorCode KIDMCPPlugInManager::Details(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	ScriptData given;
	PMString text;
	if (data == nil || data->ExtractRequestData(ScriptID(p_KIDMCPPlugInName), given) != kSuccess || given.GetPMString(text) != kSuccess)
	{
		why = "name the plug-in - as app.kesPlugInList gives it (GENAI.APLN, in any case) or by its full path";
		return kInvalidParameterError;
	}
	const std::string name = Utf8(text);
	const Config config = ReadConfig();
	const std::vector<Entry> all = Entries(config);
	const Entry* e = Find(all, name);
	if (e == nullptr)
	{
		why = "no plug-in is called \"" + name + "\" - app.kesPlugInList lists them all";
		return kInvalidParameterError;
	}

	ScriptListData rows;
	auto Row = [&rows](const std::string& what, const std::string& words) {
		ScriptListData one;
		one.push_back(Str(what));
		one.push_back(Str(words));
		rows.push_back(ScriptData(one));
	};
	if (!e->fLoaded || e->fID == kInvalidPlugin)
	{
		Row("not loaded", e->fNextStart ? "it is not loaded in this run, so what it does cannot be read" : "PluginConfig.txt leaves it out, so what it does cannot be read - it is read while it is loaded");
		data->AppendReturnData(script, methodID, ScriptData(rows));
		return kSuccess;
	}

	bool uiRead = false;
	const std::map<uint32, Roles> roles = ReadRoles(true, e->fID.Get(), uiRead);
	const std::map<uint32, Roles>::const_iterator found = roles.find(e->fID.Get());
	const Roles none;
	const Roles& r = (found != roles.end()) ? found->second : none;
	const size_t kMost = 400;		// rows of one kind: what is cut is said
	auto Rows = [&](const char* what, const std::vector<std::string>& words) {
		for (size_t i = 0; i < words.size() && i < kMost; ++i)
			Row(what, words[i]);
		if (words.size() > kMost)
			Row(what, std::to_string(words.size() - kMost) + " more not listed");
	};
	Row("classes", std::to_string(r.fClasses) + " kind(s) of object of its own");
	if (!uiRead)
		Row("menu", "not read: there is no UI half here to read the menu items and panels");
	Rows("menu", r.fMenus);
	Rows("panel", r.fPanels);
	std::vector<std::string> scriptRows(r.fScript);
	std::sort(scriptRows.begin(), scriptRows.end());
	Rows("script", scriptRows);
	for (std::map<std::string, int32>::const_iterator k = r.fKept.begin(); k != r.fKept.end(); ++k)
		Row("document data", "kept on " + k->first + " (" + std::to_string(k->second) + " interface(s))");
	std::map<uint32, int32> services;
	for (uint32 sid : r.fServices)
		++services[sid];
	for (std::map<uint32, int32>::const_iterator s = services.begin(); s != services.end(); ++s)
		Row("service", ServiceWords(s->first) + (s->second > 1 ? " (x" + std::to_string(s->second) + ")" : ""));
	for (uint32 d : r.fNeeds)
		Row("needs", NameOfId(d, all));
	// Needed by: every loaded plug-in's needs, read from InDesign's list (ReadRoles was asked about this one alone).
	InterfacePtr<const IPlugInList> list(GetExecutionContextSession(), IID_IPLUGINLIST);
	const int32 count = (list != nil) ? list->GetPluginCount() : 0;
	for (int32 i = 0; i < count; ++i)
	{
		const PluginID id = list->GetNthPlugin(i);
		const DependencyList* deps = list->GetDependentInfo(id);
		for (int32 k = 0; deps != nil; ++k)
		{
			const PluginID d = list->GetNthComponent(deps, k);
			if (d == kInvalidPlugin)
				break;
			if (d == e->fID)
				Row("needed by", NameOfId(id.Get(), all));
		}
	}
	data->AppendReturnData(script, methodID, ScriptData(rows));
	return kSuccess;
}

// End, KIDMCPPlugInManager.cpp.
