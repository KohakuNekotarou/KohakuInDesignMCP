//========================================================================================
//
//  KIDMCPIndexDom.cpp
//
//  See KIDMCPIndexDom.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPIndexDom.h"
#include "KIDMCPIndex.h"
#include "KIDMCPXPathTool.h"			// Find - document.kesXPath
#include "GUID.h"						// DECLARE_GUID - what KIDMCPScriptingDefs.h's CLSIDs need first
#include "KIDMCPID.h"
#include "KIDMCPScriptingDefs.h"		// p_KIDMCPQuerySql ...

// Interface includes:
#include "IDataBase.h"
#include "IDocument.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ITextModel.h"
#include "ITextScriptUtils.h"			// QueryTextObject - a stretch of a story as a Text

// General includes:
#include "PersistUtils.h"
#include "PMString.h"
#include "RangeData.h"
#include "RequestContext.h"
#include "ScriptData.h"
#include "ScriptingDefs.h"				// en_Nothing, c_Text
#include "Utils.h"

#include <climits>
#include <cstdio>						// sscanf_s - kid_xpath_found's words
#include <vector>

namespace
{
	const size_t kMaxRows = 20000;
	const int kXPathSeconds = 20;		///< document.kesXPath's time - the tool xpath's own when not asked

	std::string U8(PMString s)
	{
		s.SetTranslatable(kFalse);
		return s.GetUTF8String();
	}

	PMString Words(const std::string& utf8)
	{
		PMString s;
		s.SetUTF8String(utf8);
		s.SetTranslatable(kFalse);
		return s;
	}

	ScriptData Out(const KIDMCPSqlite::Value& v)
	{
		ScriptData out;
		switch (v.fKind)
		{
			case KIDMCPSqlite::Value::kInt:
				if (v.fInt >= INT_MIN && v.fInt <= INT_MAX)
					out.SetInt32(static_cast<int32>(v.fInt));
				else
					out.SetPMReal(PMReal(static_cast<double>(v.fInt)));		// (a 64-bit integer handed back fails in ExtendScript)
				break;
			case KIDMCPSqlite::Value::kReal:
				out.SetPMReal(PMReal(v.fReal));
				break;
			case KIDMCPSqlite::Value::kText:
				out.SetPMString(Words(v.fText));
				break;
			default:
				out.SetEnumeration(ScriptID(en_Nothing));
				break;
		}
		return out;
	}

	/** A value a script gave for a "?". */
	bool In(const ScriptData& given, KIDMCPSqlite::Value& out)
	{
		switch (given.GetType())
		{
			case ScriptData::s_string:
			{
				PMString s;
				given.GetPMString(s);
				out = KIDMCPSqlite::Value::Text(U8(s));
				return true;
			}
			case ScriptData::s_boolean:
			{
				bool16 b = kFalse;
				given.GetBoolean(&b);
				out = KIDMCPSqlite::Value::Int(b ? 1 : 0);
				return true;
			}
			case ScriptData::s_shortint:
			{
				int16 n = 0;
				given.GetInt16(&n);
				out = KIDMCPSqlite::Value::Int(n);
				return true;
			}
			case ScriptData::s_longint:
			{
				int32 n = 0;
				given.GetInt32(&n);
				out = KIDMCPSqlite::Value::Int(n);
				return true;
			}
			case ScriptData::s_longlongint:
			{
				int64 n = 0;
				given.GetInt64(&n);
				out = KIDMCPSqlite::Value::Int(n);
				return true;
			}
			case ScriptData::s_double:
			{
				PMReal r(0.0);
				given.GetPMReal(&r);
				const double d = ::ToDouble(r);
				// (A whole number comes from ExtendScript as a real: kept a whole number, so it equals an id.)
				if (d == static_cast<double>(static_cast<long long>(d)) && d > -9.0e15 && d < 9.0e15)
					out = KIDMCPSqlite::Value::Int(static_cast<long long>(d));
				else
					out = KIDMCPSqlite::Value::Real(d);
				return true;
			}
			case ScriptData::s_empty:
				out = KIDMCPSqlite::Value::Null();
				return true;
			case ScriptData::s_enumeration:
			{
				ScriptID id;
				given.GetEnumeration(&id);
				if (id.Get() != en_Nothing)
					return false;
				out = KIDMCPSqlite::Value::Null();
				return true;
			}
			default:
				return false;
		}
	}

	bool TextOf(IScriptRequestData* data, const ScriptID& id, std::string& out)
	{
		ScriptData given;
		PMString s;
		if (data->ExtractRequestData(id, given) != kSuccess || given.GetPMString(s) != kSuccess)
			return false;
		out = U8(s);
		return true;
	}

	/** A node kid_xpath_found named - "t story start end", "o id", "-" - as what a script gets: a Text for a stretch of a story,
		the object itself by its id, NothingEnum.NOTHING for a node no object stands for. A story or an object gone, or a stretch
		past its story's end (the document moved since it was read): false, why said. */
	bool Thing(IScriptRequestData* data, IDataBase* db, const std::string& named, ScriptData& out, std::string& why)
	{
		out.SetEnumeration(ScriptID(en_Nothing));
		unsigned long id = 0;
		long start = 0, end = 0;
		if (named.size() > 2 && named[0] == 't' && ::sscanf_s(named.c_str() + 2, "%lu %ld %ld", &id, &start, &end) == 3)
		{
			const UID story(static_cast<uint32>(id));
			why = "story " + std::to_string(id) + " moved while the expression ran - ask again";
			if (!db->IsValidUID(story))
				return false;
			InterfacePtr<ITextModel> model(db, story, UseDefaultIID());
			if (model == nil || start < 0 || start > end || end > model->TotalLength())
				return false;
			why.clear();
			InterfacePtr<IScript> text(Utils<ITextScriptUtils>()->QueryTextObject(data->GetRequestContext(), model, RangeData(start, end), ScriptID(c_Text)));
			if (text != nil)
				out.SetObject(text);
			return true;
		}
		if (named.size() > 2 && named[0] == 'o' && ::sscanf_s(named.c_str() + 2, "%lu", &id) == 1)
		{
			const UID uid(static_cast<uint32>(id));
			if (!db->IsValidUID(uid))
			{
				why = "object " + std::to_string(id) + " is gone - ask again";
				return false;
			}
			InterfacePtr<IScript> object(UIDRef(db, uid), UseDefaultIID());
			if (object != nil)
				out.SetObject(object);
		}
		return true;
	}
}


ErrorCode KIDMCPIndexDom::Query(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<IDocument> doc(::GetUIDRef(script), UseDefaultIID());
	if (doc == nil)
	{
		why = "kesQuery is a document's - app.activeDocument.kesQuery(\"select ...\")";
		return kFailure;
	}
	std::string sql;
	if (!TextOf(data, ScriptID(p_KIDMCPQuerySql), sql))
	{
		why = "give the statement - doc.kesQuery(\"select count(*) from items\"); the tables: doc.kesQuery(\"select * from meta.tables\")";
		return kFailure;
	}
	std::vector<KIDMCPSqlite::Value> parameters;
	ScriptData given;
	if (data->ExtractRequestData(ScriptID(p_KIDMCPQueryParameters), given) == kSuccess)
	{
		ScriptListData list;
		if (given.GetType() != ScriptData::s_list || given.GetList(list) != kSuccess)
		{
			list.clear();
			list.push_back(given);
		}
		for (size_t i = 0; i < list.size(); ++i)
		{
			KIDMCPSqlite::Value v;
			if (!In(list[i], v))
			{
				why = "parameter " + std::to_string(i + 1) + ": a number, a string, true or false, or NothingEnum.NOTHING (NULL)";
				return kFailure;
			}
			parameters.push_back(v);
		}
	}
	KIDMCPIndex::Answer answer;
	if (!KIDMCPIndex::Query(doc, sql, parameters, kMaxRows, false, answer, why))
		return kFailure;
	if (answer.fTotal > kMaxRows)
	{
		why = "the statement answers " + std::to_string(answer.fTotal) + " rows; at most " + std::to_string(kMaxRows)
			+ " come back to a script - LIMIT and OFFSET take them in parts, or count them in the statement";
		return kFailure;
	}
	ScriptListData rows;
	{
		ScriptListData header;
		for (size_t c = 0; c < answer.fColumns.size(); ++c)
		{
			ScriptData name;
			name.SetPMString(Words(answer.fColumns[c]));
			header.push_back(name);
		}
		ScriptData one;
		one.SetList(header);
		rows.push_back(one);
	}
	for (size_t r = 0; r < answer.fRows.size(); ++r)
	{
		ScriptListData row;
		for (size_t c = 0; c < answer.fRows[r].size(); ++c)
			row.push_back(Out(answer.fRows[r][c]));
		ScriptData one;
		one.SetList(row);
		rows.push_back(one);
	}
	ScriptData out;
	out.SetList(rows);
	data->AppendReturnData(script, methodID, out);
	return kSuccess;
}

ErrorCode KIDMCPIndexDom::IndexTable(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<IDocument> doc(::GetUIDRef(script), UseDefaultIID());
	if (doc == nil)
	{
		why = "kesIndexTable is a document's";
		return kFailure;
	}
	std::string table, objects;
	if (!TextOf(data, ScriptID(p_KIDMCPIndexTableName), table))
	{
		why = "give the table's name - doc.kesIndexTable(\"cells\", \"stories/tables/cells\", [\"id\", \"contents\", \"row=parentRow.index\"])";
		return kFailure;
	}
	TextOf(data, ScriptID(p_KIDMCPIndexObjects), objects);
	std::vector<std::string> columns;
	ScriptData given;
	if (data->ExtractRequestData(ScriptID(p_KIDMCPIndexColumns), given) == kSuccess)
	{
		ScriptListData list;
		if (given.GetType() != ScriptData::s_list || given.GetList(list) != kSuccess)
		{
			list.clear();
			list.push_back(given);
		}
		for (size_t i = 0; i < list.size(); ++i)
		{
			PMString s;
			if (list[i].GetPMString(s) != kSuccess)
			{
				why = "a column is a string - \"contents\" or \"row=parentRow.index\"";
				return kFailure;
			}
			if (!s.IsEmpty())
				columns.push_back(U8(s));
		}
	}
	if (!columns.empty() && objects.empty())
	{
		why = "give the table's objects - steps from the document, as \"stories/tables/cells\"";
		return kFailure;
	}
	std::vector<std::string> names;
	if (!KIDMCPIndex::Define(doc, table, objects, columns, names, why))
		return kFailure;
	ScriptListData list;
	for (size_t i = 0; i < names.size(); ++i)
	{
		ScriptData name;
		name.SetPMString(Words(names[i]));
		list.push_back(name);
	}
	ScriptData out;
	out.SetList(list);
	data->AppendReturnData(script, methodID, out);
	return kSuccess;
}

ErrorCode KIDMCPIndexDom::XPath(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<IDocument> doc(::GetUIDRef(script), UseDefaultIID());
	if (doc == nil)
	{
		why = "kesXPath is a document's - app.activeDocument.kesXPath(\"//paragraph[@style = 'Heading 1']\")";
		return kFailure;
	}
	std::string expression;
	if (!TextOf(data, ScriptID(p_KIDMCPXPathExpression), expression) || expression.empty())
	{
		why = "give the expression - doc.kesXPath(\"//paragraph[@style = 'Heading 1']\"); the tree is the tool xpath's";
		return kFailure;
	}
	KIDMCPXPathTool::Found found;
	if (!KIDMCPXPathTool::Find(doc, expression, kXPathSeconds, kMaxRows, found, why))
		return kFailure;
	if (found.fPlaceless > 0)
	{
		why = std::to_string(found.fPlaceless) + " of the nodes the expression finds are none of the document's things (the document node"
			+ " itself: /) - ask for its things: //paragraph, //item";
		return kFailure;
	}
	// NOTHING COMES BACK CUT SHORT: a script that changes what it was handed would change part of what it asked for.
	if (found.fNodes > found.fTargets.size())
	{
		why = "the expression finds " + std::to_string(found.fNodes) + " nodes; at most " + std::to_string(kMaxRows)
			+ " come back to a script - narrow it, or take them in parts: (//paragraph)[position() = 1 to 20000]";
		return kFailure;
	}
	if (found.fValueCount > found.fValues.size())
	{
		why = "the expression gives " + std::to_string(found.fValueCount) + " values; a script gets at most "
			+ std::to_string(found.fValues.size()) + " - ask for the nodes (they come back as the document's objects) and read what you need of them";
		return kFailure;
	}
	IDataBase* const db = ::GetDataBase(doc);
	ScriptListData list;
	for (size_t i = 0; i < found.fTargets.size(); ++i)
	{
		ScriptData one;
		if (!Thing(data, db, found.fTargets[i], one, why))
			return kFailure;
		list.push_back(one);
	}
	for (size_t i = 0; i < found.fValues.size(); ++i)
	{
		ScriptData one;
		one.SetPMString(Words(found.fValues[i]));
		list.push_back(one);
	}
	ScriptData out;
	out.SetList(list);
	data->AppendReturnData(script, methodID, out);
	return kSuccess;
}

// End, KIDMCPIndexDom.cpp.
