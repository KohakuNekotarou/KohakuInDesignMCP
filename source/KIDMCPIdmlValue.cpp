//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPIdmlValue.cpp - app.kesIdmlValue / kesSetIdmlValue: see KIDMCPIdmlValue.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IApplication.h"
#include "IScript.h"
#include "IScriptEngine.h"
#include "IScriptInfoManager.h"
#include "IScriptManager.h"
#include "IScriptRequestData.h"
#include "IScriptRequestHandler.h"
#include "IScriptUtils.h"
#include "IScriptVersionInfo.h"
#include "ISession.h"

// General includes:
#include "ErrorUtils.h"
#include "INXCoreID.h"			// kINXExpandedExportScriptManagerBoss, kINXExpandedImportScriptManagerBoss
#include "RequestContext.h"
#include "ScriptData.h"
#include "ScriptInfo.h"
#include "ScriptingDefs.h"		// kFormAll
#include "ScriptingID.h"		// kScriptInfoStringType
#include "Utils.h"

#include <algorithm>
#include <set>
#include <sstream>
#include <vector>

// Project includes:
#include "KIDMCPIdmlValue.h"
#include "KIDMCPScriptingDefs.h"	// e_KIDMCPIdmlValue, p_KIDMCPIdmlObject, p_KIDMCPToolName, p_KIDMCPIdmlValue

namespace
{
std::string U8(const PMString& s)
{
	PMString copy(s);
	copy.SetTranslatable(kFalse);
	return copy.GetUTF8String().c_str();
}

std::string FourCC(uint32 v)
{
	const char c[5] = { static_cast<char>(v >> 24), static_cast<char>(v >> 16), static_cast<char>(v >> 8), static_cast<char>(v), 0 };
	return c;
}

/* One side of InDesign's IDML DOM - the export one (what an IDML file is written from) or the import one (what one is read
   into) - with the calling script's engine and locale. */
struct IdmlDom
{
	EngineContext context;
	InterfacePtr<IScriptRequestHandler> handler;
	InterfacePtr<IScriptInfoManager> info;
	InterfacePtr<IScriptEngine> engine;
};

bool OpenDom(IScriptRequestData* data, bool import, IdmlDom& dom, std::string& why)
{
	Utils<IScriptUtils> utils;
	InterfacePtr<IScriptManager> manager(utils.Exists() ? utils->QueryScriptManager(import ? kINXExpandedImportScriptManagerBoss
																						   : kINXExpandedExportScriptManagerBoss) : nil);
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IScriptVersionInfo> versions(app, UseDefaultIID());
	dom.engine.reset(data->GetRequestContext().QueryScriptEngine());
	if (manager == nil || versions == nil || dom.engine == nil)
	{
		why = std::string("InDesign's IDML ") + (import ? "import" : "export") + " DOM could not be reached";
		return false;
	}
	// THE CALLING SCRIPT'S ENGINE IN THE CONTEXT (2026-11-09, the dogfood): with none, a length came in the document's rulers
	//  whatever app.scriptPreferences.measurementUnit said - 10 for a gradient's 10 mm where the script's DOM said 28.35 (POINTS
	//  set) - as ScriptData::SetUnit converts to the engine's preference only when there is an engine (ScriptData.h).
	dom.context = EngineContext(manager, versions->GetCurrentScriptDOMVersion(), data->GetRequestContext().GetLocale(), dom.engine.get());
	dom.handler.reset(utils->QueryScriptRequestHandler(dom.context));
	dom.info.reset(utils->QueryScriptInfoManager(dom.context));
	if (dom.handler == nil || dom.info == nil)
	{
		why = std::string("InDesign's IDML ") + (import ? "import" : "export") + " DOM has no request handler or no dictionary here";
		return false;
	}
	return true;
}

/* The property of `object` that `context` spells `name`, or nil; `element` is the object there. */
const ScriptInfo::PropertyScriptElement* Named(IScript* object, const std::string& name, const RequestContext& context,
											   const ScriptInfo::ObjectScriptElement*& element)
{
	element = (object != nil) ? object->GetObjectInfo(context) : nil;
	if (element == nil)
		return nil;
	for (ScriptInfo::PropertyProviderIterator it = element->Properties(); it.current() != it.end(); ++it)
	{
		const ScriptInfo::PropertyScriptElement* const property = it->Element();
		if (property != nil && U8(property->GetFormattedName(context, kPropertyElement)) == name)
			return property;
	}
	return nil;
}

/* The child object type of `object` that `context` spells `name` (an IDML DOM's DocumentPreference under Document - a child
   there, where a script's DOM has documentPreferences, a property), or nil. */
const ScriptInfo::ObjectScriptElement* ChildNamed(IScript* object, const std::string& name, const RequestContext& context)
{
	const ScriptInfo::ObjectScriptElement* const element = (object != nil) ? object->GetObjectInfo(context) : nil;
	if (element == nil)
		return nil;
	for (ScriptInfo::ChildProviderIterator it = element->Children(); it.current() != it.end(); ++it)
	{
		// Through the base: ObjectScriptElement's own GetFormattedName is private (KIDMCPDom.cpp's FormattedName does the same).
		const ScriptInfo::BaseScriptInfo* const child = it->Element();
		if (child != nil && U8(child->GetFormattedName(context, kObjectElement)) == name)
			return it->Element();
	}
	return nil;
}

/* Whether a script's DOM gives the object a property of that ScriptID - and, when it does, its name there. */
bool ScriptHas(IScript* object, const ScriptID& id, const RequestContext& script, std::string* nameThere = nil)
{
	const ScriptInfo::ObjectScriptElement* const element = (object != nil) ? object->GetObjectInfo(script) : nil;
	if (element == nil)
		return false;
	for (ScriptInfo::PropertyProviderIterator it = element->Properties(); it.current() != it.end(); ++it)
	{
		const ScriptInfo::PropertyScriptElement* const property = it->Element();
		if (property != nil && property->GetScriptID() == id)
		{
			if (nameThere != nil)
				*nameThere = U8(property->GetFormattedName(script, kPropertyElement));
			return true;
		}
	}
	return false;
}

/* What the object is called - in a script's DOM where it has a form there, else in the IDML DOM. */
std::string ObjectWord(IScript* object, const IdmlDom& dom, const RequestContext& script)
{
	const ScriptInfo::ObjectScriptElement* element = (object != nil) ? object->GetObjectInfo(script) : nil;
	const RequestContext* context = &script;
	if (element == nil && object != nil)
	{
		element = object->GetObjectInfo(dom.context);
		context = &dom.context;
	}
	// Through the base: ObjectScriptElement's own GetFormattedName is private (KIDMCPDom.cpp's FormattedName does the same).
	const ScriptInfo::BaseScriptInfo* const base = element;
	return (base != nil) ? U8(base->GetFormattedName(*context, kObjectElement)) : std::string("the object");
}

/* The names the IDML DOM gives the object, sorted - every one, or (idmlOnly) those a script's DOM has none of; Self left out. */
std::string NamesOf(IScript* object, const IdmlDom& dom, const RequestContext& script, bool idmlOnly)
{
	const ScriptInfo::ObjectScriptElement* const element = (object != nil) ? object->GetObjectInfo(dom.context) : nil;
	if (element == nil)
		return std::string();
	std::vector<std::string> names;
	for (ScriptInfo::PropertyProviderIterator it = element->Properties(); it.current() != it.end(); ++it)
	{
		const ScriptInfo::PropertyScriptElement* const property = it->Element();
		if (property == nil || (idmlOnly && ScriptHas(object, property->GetScriptID(), script)))
			continue;
		const std::string name = U8(property->GetFormattedName(dom.context, kPropertyElement));
		if (!name.empty() && name != "Self")
			names.push_back(name);
	}
	std::sort(names.begin(), names.end());
	std::string all;
	for (size_t i = 0; i < names.size(); ++i)
		all += (i == 0 ? "" : ", ") + names[i];
	return all;
}

std::string NoSuchName(IScript* object, const std::string& name, const IdmlDom& dom, const RequestContext& script)
{
	const std::string kind = ObjectWord(object, dom, script);
	const std::string only = NamesOf(object, dom, script, true);
	return kind + " has no " + name + " in InDesign's IDML DOM - the names it has there and a script's DOM has not: "
		+ (only.empty() ? std::string("none") : only) + " (every one of its names: the dom tool, object=" + kind + " client=idml)";
}

/* One property read through one side's request handler, with a request data that goes when it returns. */
bool ReadOne(IScript* object, const ScriptInfo::PropertyScriptElement* property, const IdmlDom& dom, ScriptData& out)
{
	InterfacePtr<IScriptRequestData> request(dom.engine->CreateScriptRequestData());
	if (request == nil)
		return false;
	request->SetRequestContext(dom.context);
	if (dom.handler->DoGetProperty(object, property->GetScriptID(), request) != kSuccess || request->GetNumReturnData(object) == 0
		|| request->GetNthReturnData(object, 0).GetErrorCode() != kSuccess)
	{
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		return false;
	}
	out = request->GetNthReturnData(object, 0).GetReturnValue();
	return true;
}

/* A child object of `object` - a singleton the IDML DOM keeps as a child (its DocumentPreference) - through one side's request
   handler (KIDMCPAllValues reads its children the same way: DoGetObject with kFormAll). false, with why, for none or for more
   than one (a collection: kesIdmlValue reads through one object). */
bool ReadChild(IScript* object, const ScriptInfo::ObjectScriptElement* child, const std::string& name, const IdmlDom& dom, ScriptData& out,
			   std::string& why)
{
	InterfacePtr<IScriptRequestData> request(dom.engine->CreateScriptRequestData());
	if (request == nil)
	{
		why = "no request could be made of InDesign's IDML DOM";
		return false;
	}
	request->SetRequestContext(dom.context);
	dom.handler->DoGetObject(object, child->GetScriptID(), kFormAll, ScriptData(), request);
	ErrorUtils::PMSetGlobalErrorCode(kSuccess);
	if (request->GetNumReturnData(object) == 0 || request->GetNthReturnData(object, 0).GetErrorCode() != kSuccess)
	{
		why = "InDesign's IDML DOM gives no " + name + " here";
		return false;
	}
	const ScriptData value = request->GetNthReturnData(object, 0).GetReturnValue();
	if (value.GetType() == ScriptData::s_object)
	{
		out = value;
		return true;
	}
	ScriptList list;
	if (value.GetObjectList(list) != kSuccess || list.empty())
	{
		why = "InDesign's IDML DOM gives no " + name + " here";
		return false;
	}
	if (list.size() > 1)
	{
		std::ostringstream o;
		o << name << " is " << list.size() << " objects here, a collection - kesIdmlValue reads through one object";
		why = o.str();
		return false;
	}
	out.SetObject(list[0].get());
	return true;
}

/* Whether a script's DOM reaches a child of that type from the object: one of its properties gives an object of the type
   (Document's documentPreferences, the DocumentPreference an IDML DOM keeps as a child), or it is a child there too. */
bool ScriptReachesChild(IScript* object, const ScriptID& childType, const RequestContext& script)
{
	const ScriptInfo::ObjectScriptElement* const element = (object != nil) ? object->GetObjectInfo(script) : nil;
	Utils<IScriptUtils> utils;
	InterfacePtr<IScriptInfoManager> info((element != nil && utils.Exists()) ? utils->QueryScriptInfoManager(script) : nil);
	if (info == nil)
		return false;
	for (ScriptInfo::PropertyProviderIterator it = element->Properties(); it.current() != it.end(); ++it)
	{
		const ScriptInfo::PropertyScriptElement* const property = it->Element();
		if (property == nil)
			continue;
		const ScriptInfo::TypeInfo type = property->GetStorageType(element);
		const ScriptInfo::ObjectScriptElement* const of = type.IsObjectType(script) ? info->FindObject(type.GetType()) : nil;
		if (of != nil && of->GetScriptID() == childType)
			return true;
	}
	for (ScriptInfo::ChildProviderIterator it = element->Children(); it.current() != it.end(); ++it)
		if (it->Element() != nil && it->Element()->GetScriptID() == childType)
			return true;
	return false;
}

/* One name of a path read of `at` - a property, or else a child object (the IDML DOM keeps preferences as children). `reachable`
   goes false once the name is the IDML DOM's alone. */
bool ReadName(IScript* at, const std::string& name, const IdmlDom& dom, const RequestContext& script, bool& reachable, ScriptData& out,
			  std::string& why)
{
	const ScriptInfo::ObjectScriptElement* element = nil;
	const ScriptInfo::PropertyScriptElement* const property = Named(at, name, dom.context, element);
	if (property != nil)
	{
		if (reachable && !ScriptHas(at, property->GetScriptID(), script))
			reachable = false;
		if (!ReadOne(at, property, dom, out))
		{
			why = "InDesign's IDML DOM gives " + ObjectWord(at, dom, script) + " no " + name + " here (an IDML would leave it out)";
			return false;
		}
		return true;
	}
	const ScriptInfo::ObjectScriptElement* const child = ChildNamed(at, name, dom.context);
	if (child == nil)
	{
		why = NoSuchName(at, name, dom, script);
		return false;
	}
	if (reachable && !ScriptReachesChild(at, child->GetScriptID(), script))
		reachable = false;
	return ReadChild(at, child, name, dom, out, why);
}

/* The path's names: "DocumentPreference/PageWidth" -> DocumentPreference, PageWidth. false for an empty one. */
bool Split(const std::string& path, std::vector<std::string>& names)
{
	names.clear();
	std::string one;
	for (size_t i = 0; i <= path.size(); ++i)
	{
		if (i == path.size() || path[i] == '/')
		{
			if (one.empty())
				return false;
			names.push_back(one);
			one.clear();
		}
		else
			one += path[i];
	}
	return !names.empty();
}

/* Follows every name of the path but the last - each an object - from `start` through one side's DOM. `at` is then the object
   the last name is of (`holder` keeps it), and `reachable` whether a script's DOM reaches it: false once a name on the way is
   the IDML DOM's alone (a story's TextImportPreferences - nothing below it is a script's to write by another name). */
bool Walk(IScript* start, const std::vector<std::string>& names, const IdmlDom& dom, const RequestContext& script,
		  InterfacePtr<IScript>& holder, IScript*& at, bool& reachable, std::string& why)
{
	at = start;
	reachable = true;
	for (size_t i = 0; i + 1 < names.size(); ++i)
	{
		ScriptData value;
		if (!ReadName(at, names[i], dom, script, reachable, value, why))
			return false;
		if (value.GetType() != ScriptData::s_object)
		{
			why = names[i] + " is no object to read " + names[i + 1] + " of";
			return false;
		}
		InterfacePtr<IScript> next(value.QueryObject());
		if (next == nil)
		{
			why = names[i] + " is nothing here (null), so it has no " + names[i + 1];
			return false;
		}
		holder.reset(next.forget());
		at = holder.get();
	}
	return true;
}

/* A value of the IDML export DOM as the calling script is given it: an enumeration by IDML's spelling, a length in points, an
   object a script's DOM has a form for as itself, a list member by member. false, with why, for an object it has no form for. */
bool ForScript(const ScriptData& v, const IdmlDom& dom, const RequestContext& script, const std::string& path, ScriptData& out,
			   std::string& why)
{
	switch (v.GetType())
	{
	case ScriptData::s_enumeration:
	{
		ScriptID e;
		v.GetEnumeration(&e);
		PMString spelled = dom.info->FindEnumValueName(e);
		if (spelled.IsEmpty())
			spelled = PMString(("'" + FourCC(e.Get()) + "'").c_str());
		spelled.SetTranslatable(kFalse);
		out.SetPMString(spelled);
		return true;
	}
	case ScriptData::s_unit:
	{
		PMReal points;
		if (v.RetrieveUnit(&points) == kSuccess)
			out.SetPMReal(points);
		else
			out = v;
		return true;
	}
	case ScriptData::s_object:
	{
		InterfacePtr<IScript> object(v.QueryObject());
		if (object == nil)
		{
			out = v;
			return true;
		}
		// AS ITSELF ONLY WHEN IT IS ITSELF: a persistent object's own IScript (the one its UIDRef gives) that a script's DOM has a
		// form for. A proxy the IDML DOM made has no UID - handed to a script it would stand for a place the script cannot reach.
		const UIDRef ref = ::GetUIDRef(object);
		InterfacePtr<IScript> own((ref.GetDataBase() != nil && ref.GetUID() != kInvalidUID) ? ref : UIDRef(nil, kInvalidUID), UseDefaultIID());
		if (own != nil && own.get() == object.get() && object->GetObjectInfo(script) != nil)
		{
			out.SetObject(own.get());
			return true;
		}
		why = path + " is " + ObjectWord(object, dom, script) + ", an object a script's DOM has no form for here - read a name of it as "
			+ path + "/<name>: " + NamesOf(object, dom, script, false);
		return false;
	}
	case ScriptData::s_objectlist:
	{
		ScriptList objects;
		ScriptListData converted;
		v.GetObjectList(objects);
		for (size_t i = 0; i < objects.size(); ++i)
		{
			ScriptData one;
			if (!ForScript(ScriptData(objects[i].get()), dom, script, path, one, why))
				return false;
			converted.push_back(one);
		}
		out.SetList(converted);
		return true;
	}
	case ScriptData::s_list:
	{
		ScriptListData items, converted;
		v.GetList(items);
		for (size_t i = 0; i < items.size(); ++i)
		{
			ScriptData one;
			if (!ForScript(items[i], dom, script, path, one, why))
				return false;
			converted.push_back(one);
		}
		out.SetList(converted);
		return true;
	}
	default:
		out = v;
		return true;
	}
}

/* Every enumeration the property's type is or holds (a variable type's members), in the import DOM's dictionary. */
void EnumsOf(const ScriptInfo::TypeInfo& type, const IdmlDom& dom, std::vector<const ScriptInfo::EnumScriptElement*>& enums, bool& takesString)
{
	if (type.IsVariableType())
	{
		const ScriptInfo::TypeInfoList& members = type.GetVariableTypes();
		for (size_t i = 0; i < members.size(); ++i)
			EnumsOf(members[i], dom, enums, takesString);
		return;
	}
	if (type.GetType() == kScriptInfoStringType)
		takesString = true;
	if (type.IsEnumType(dom.context))
		if (const ScriptInfo::EnumScriptElement* const enumeration = dom.info->FindEnum(type.GetType()))
			enums.push_back(enumeration);
}

/* The calling script's value as the IDML import DOM takes it: a word becomes the enumerator IDML spells so where the property
   is an enumeration; the rest as given. false, with why, for a word none of its enumerators is. */
bool ForImport(const ScriptData& given, const ScriptInfo::PropertyScriptElement* property, const ScriptInfo::ObjectScriptElement* element,
			   const IdmlDom& dom, const std::string& name, ScriptData& out, std::string& why)
{
	out = given;
	PMString word;
	if (given.GetType() != ScriptData::s_string || given.GetPMString(word) != kSuccess)
		return true;
	std::vector<const ScriptInfo::EnumScriptElement*> enums;
	bool takesString = false;
	EnumsOf(property->GetStorageType(element, kTrue), dom, enums, takesString);
	if (enums.empty())
		return true;
	const std::string wanted = U8(word);
	std::vector<std::string> spelled;
	for (size_t i = 0; i < enums.size(); ++i)
	{
		const ScriptInfo::EnumValueList& values = enums[i]->GetValues();
		for (size_t j = 0; j < values.size(); ++j)
		{
			const ScriptInfo::BaseScriptInfo* const value = &values[j];
			const std::string one = U8(value->GetFormattedName(dom.context, kEnumValueElement));
			if (one == wanted)
			{
				out.SetEnumeration(values[j].GetScriptID());
				return true;
			}
			spelled.push_back(one);
		}
	}
	if (takesString)
		return true;
	std::string all;
	for (size_t i = 0; i < spelled.size(); ++i)
		all += (i == 0 ? "" : ", ") + spelled[i];
	why = name + " takes " + all + " (as an IDML spells them) - \"" + wanted + "\" is none of them";
	return false;
}

/* The object and the name (or path) every call is given. */
bool Arguments(IScriptRequestData* data, InterfacePtr<IScript>& object, std::vector<std::string>& names, std::string& path, std::string& why)
{
	ScriptData given, name;
	PMString text;
	if (data->ExtractRequestData(p_KIDMCPIdmlObject, given) != kSuccess || given.GetType() != ScriptData::s_object)
	{
		why = "give the object first - a page, a style, a page item, document.dataMergeProperties, a document";
		return false;
	}
	object.reset(given.QueryObject());
	if (object == nil)
	{
		why = "the object given is null - give a page, a style, a page item, document.dataMergeProperties, a document";
		return false;
	}
	if (data->ExtractRequestData(p_KIDMCPToolName, name) != kSuccess || name.GetPMString(text) != kSuccess || text.IsEmpty())
	{
		why = "give the name as an IDML file writes it (UseMasterGrid), or a path through objects (DocumentPreference/PageWidth)";
		return false;
	}
	path = U8(text);
	if (!Split(path, names))
	{
		why = "\"" + path + "\" has an empty name in it - names are joined by one / (DocumentPreference/PageWidth)";
		return false;
	}
	return true;
}
}	// anonymous namespace

ErrorCode KIDMCPIdmlValue::Get(IScriptRequestData* data, IScript* app, std::string& why)
{
	InterfacePtr<IScript> object;
	std::vector<std::string> names;
	std::string path;
	if (!Arguments(data, object, names, path, why))
		return kInvalidParameterError;
	IdmlDom dom;
	if (!OpenDom(data, false, dom, why))
		return kFailure;
	const RequestContext& script = data->GetRequestContext();
	InterfacePtr<IScript> holder;
	IScript* at = nil;
	bool reachable = true;
	if (!Walk(object, names, dom, script, holder, at, reachable, why))
		return kInvalidParameterError;
	ScriptData value, out;
	if (!ReadName(at, names.back(), dom, script, reachable, value, why))
		return kInvalidParameterError;
	if (!ForScript(value, dom, script, path, out, why))
		return kInvalidParameterError;
	data->AppendReturnData(app, ScriptID(e_KIDMCPIdmlValue), out);
	return kSuccess;
}

namespace
{
/* The value written under the last of `names`, on the object the names before it lead to from `object`.
   onlyWhatScriptingLacks: kesSetIdmlValue's rule - a name a script's DOM has is refused, with the script's own name. */
ErrorCode WriteNamed(IScriptRequestData* data, IScript* object, const std::vector<std::string>& names, const std::string& path,
					 const ScriptData& given, bool onlyWhatScriptingLacks, std::string& why)
{
	const std::string last = names.back();
	if (last == "Self")
	{
		why = "Self is the object's identity in an IDML file - kesSetIdmlValue never writes it";
		return kInvalidParameterError;
	}
	IdmlDom reader, writer;
	if (!OpenDom(data, false, reader, why) || !OpenDom(data, true, writer, why))
		return kFailure;
	const RequestContext& script = data->GetRequestContext();
	// The path is walked through the IMPORT DOM - the side that writes - so the object written is one of its own.
	InterfacePtr<IScript> holder;
	IScript* at = nil;
	bool reachable = true;
	if (!Walk(object, names, writer, script, holder, at, reachable, why))
		return kInvalidParameterError;
	const ScriptInfo::ObjectScriptElement* element = nil;
	const ScriptInfo::PropertyScriptElement* const property = Named(at, last, writer.context, element);
	if (property == nil)
	{
		// In the export DOM and not the import one: written out to an IDML, never read back from one (an object style's
		// StrokeDashAndGap - the second net's #1).
		const ScriptInfo::ObjectScriptElement* exported = nil;
		if (Named(at, last, reader.context, exported) != nil)
			why = ObjectWord(at, reader, script) + "'s " + last + " is written out to an IDML and never read back from one - InDesign's IDML import has no way to set it";
		else
			why = NoSuchName(at, last, reader, script);
		return kInvalidParameterError;
	}
	std::string scriptName;
	if (onlyWhatScriptingLacks && reachable && ScriptHas(at, property->GetScriptID(), script, &scriptName))
	{
		why = last + " is in a script's DOM - write " + scriptName + " (kesSetIdmlValue writes only what scripting has no name for)";
		return kInvalidParameterError;
	}
	ScriptData value;
	if (!ForImport(given, property, element, writer, last, value, why))
		return kInvalidParameterError;

	// THE REQUEST DATA GOES WHEN THIS RETURNS. The value goes under the property's own ID,
	//  where a provider extracts it (KohakuGraph's KGDomCall::Put).
	InterfacePtr<IScriptRequestData> request(writer.engine->CreateScriptRequestData());
	if (request != nil)
		request->SetRequestContext(writer.context);
	if (request == nil || request->InsertRequestData(property->GetScriptID(), value) != kSuccess)
	{
		why = "the value could not be handed to InDesign's IDML import DOM";
		return kFailure;
	}
	const ErrorCode e = writer.handler->DoSetProperty(at, property->GetScriptID(), request);
	const ErrorCode answered = (request->GetNumReturnData(at) > 0) ? request->GetNthReturnData(at, 0).GetErrorCode() : kSuccess;
	if (e != kSuccess || answered != kSuccess)
	{
		const PMString said = (request->GetNumReturnData(at) > 0) ? request->GetNthReturnData(at, 0).GetErrorString() : PMString();
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		std::ostringstream o;
		o << "InDesign's IDML import did not take " << path;
		if (!said.IsEmpty())
			o << ": " << U8(said);
		else
			o << " (error " << (e != kSuccess ? e : answered) << ")";
		why = o.str();
		return kFailure;
	}
	return kSuccess;
}
}	// anonymous namespace

ErrorCode KIDMCPIdmlValue::Set(IScriptRequestData* data, IScript* app, std::string& why)
{
	(void) app;
	InterfacePtr<IScript> object;
	std::vector<std::string> names;
	std::string path;
	if (!Arguments(data, object, names, path, why))
		return kInvalidParameterError;
	ScriptData given;
	if (data->ExtractRequestData(p_KIDMCPIdmlValue, given) != kSuccess)
	{
		why = "give the value third - as kesIdmlValue reads it";
		return kInvalidParameterError;
	}
	return WriteNamed(data, object, names, path, given, true, why);
}

ErrorCode KIDMCPIdmlValue::Write(IScriptRequestData* data, IScript* object, const std::string& path, const ScriptData& value, std::string& why)
{
	std::vector<std::string> names;
	if (data == nil || object == nil || !Split(path, names))
	{
		why = "no object, or no name, to write through InDesign's IDML import DOM";
		return kInvalidParameterError;
	}
	return WriteNamed(data, object, names, path, value, false, why);
}

// End, KIDMCPIdmlValue.cpp.
