//========================================================================================
//
//  KIDMCPTableMove.cpp - row / column .kesMove and .kesDuplicate: see KIDMCPTableMove.h for why and what was measured.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IScript.h"
#include "IScriptCellRef.h"				// the table and the rows or columns a Row or Column script object stands for
#include "IScriptRequestData.h"
#include "ITableTextContainer.h"		// the table's story - whose lock is asked
#include "ITableCommands.h"				// MoveRows / MoveColumns - the drag's own
#include "ITableModel.h"
#include "ITextModel.h"
#include "ErrorUtils.h"
#include "GenericID.h"					// kObjectIsLockedError - InDesign's own "Object is locked"
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"
#include "ScriptingDefs.h"				// c_TableRow / c_TableColumn - what kind of object a script object is
#include "TableTypes.h"

#include "KIDMCPTableMove.h"
#include "KIDMCPEnumWords.h"			// AsWord - LocationOptions' members as the position's words
#include "KIDMCPStoryLock.h"			// Held - a table in a locked story is refused
#include "KIDMCPScriptingDefs.h"

#include <algorithm>
#include <string>
#include <vector>

namespace
{
/** Rows or columns [first, end) of a table. */
struct Span
{
	int32 first;
	int32 end;
};

bool ByFirst(const Span& a, const Span& b)
{
	return a.first < b.first;
}

/** What one Row or Column script object stands for: its table, rows or columns, and which. @return false when it is neither. */
bool Read(IScript* object, const RequestContext& context, UIDRef& table, bool& rows, Span& span)
{
	InterfacePtr<IScriptCellRef> ref(object, UseDefaultIID());
	if (object == nil || ref == nil)
		return false;
	const ScriptID type = object->GetObjectType(context);
	if (type.Get() == c_TableRow)
		rows = true;
	else if (type.Get() == c_TableColumn)
		rows = false;
	else
		return false;
	GridArea area;
	if (ref->GetRange(area) != kSuccess)
		return false;
	table = ref->GetModel();
	span.first = rows ? area.topRow : area.leftCol;
	span.end = rows ? area.bottomRow : area.rightCol;
	return span.end > span.first;
}

/** Whether a merged cell crosses the line before row (or column) `line` - one that begins before it and reaches it. The table's own
	edges (0 and the count) are crossed by nothing. */
bool CrossedByMergedCell(const ITableModel* table, bool rows, int32 line)
{
	const int32 count = rows ? table->GetTotalRows().count : table->GetTotalCols().count;
	if (line <= 0 || line >= count)
		return false;
	const int32 along = rows ? table->GetTotalCols().count : table->GetTotalRows().count;
	for (int32 k = 0; k < along;)
	{
		const GridAddress at = rows ? GridAddress(line, k) : GridAddress(k, line);
		const GridArea cell = table->GetCellArea(table->FindCellAnchor(at));
		if ((rows ? cell.topRow : cell.leftCol) < line)
			return true;
		const int32 next = rows ? cell.rightCol : cell.bottomRow;		// past this cell along the line
		k = (next > k) ? next : k + 1;
	}
	return false;
}

/** Which part of the table a row is in: 0 the header rows, 1 the body rows, 2 the footer rows. */
int32 PartOf(const ITableModel* table, int32 row)
{
	const RowRange header = table->GetHeaderRows(), body = table->GetBodyRows();
	if (row < header.start + header.count)
		return 0;
	return (row < body.start + body.count) ? 1 : 2;
}

/** Says why in words (the global error, which the script engine throws) and answers every object with the error. */
void Refuse(const ScriptID& methodID, IScriptRequestData* data, const ScriptList& scriptList, ErrorCode error, const std::string& why)
{
	PMString text;
	text.SetUTF8String(std::string("kes: ") + why);
	text.SetTranslatable(kFalse);
	// SET AGAIN FOR EACH OBJECT: the answer appended takes the global error's code and words AND CLEARS IT
	//  (ScriptReturnData::CheckGlobalErrorCode) - set once, the second of several objects carried the code alone, and the script was
	//  thrown InDesign's bare "invalid parameter" (measured 2026-11-07, suite catalogpicks: rows.itemByRange(0, 2)).
	for (size_t i = 0; i < scriptList.size(); ++i)
	{
		ErrorUtils::PMSetGlobalErrorCode(error, &text);
		data->AppendReturnData(scriptList[i], methodID, error);
	}
}
}	// anonymous namespace


void KIDMCPTableMove::MoveList(const ScriptID& methodID, IScriptRequestData* data, const ScriptList& scriptList)
{
	if (scriptList.empty())
		return;
	const bool duplicate = (methodID.Get() == e_KIDMCPDuplicate);
	const RequestContext& context = data->GetRequestContext();

	// What is moved: rows or columns of one table, side by side.
	UIDRef table(nil, kInvalidUID);
	bool rows = true;
	std::vector<Span> spans;
	for (size_t i = 0; i < scriptList.size(); ++i)
	{
		UIDRef itsTable(nil, kInvalidUID);
		bool itsRows = true;
		Span span = { 0, 0 };
		if (!Read(scriptList[i], context, itsTable, itsRows, span))
			return Refuse(methodID, data, scriptList, kInvalidParameterError, "kesMove and kesDuplicate are a table row's or column's "
																				 "(table.rows[n], table.columns[n])");
		if (i == 0)
		{
			table = itsTable;
			rows = itsRows;
		}
		else if (itsTable != table || itsRows != rows)
			return Refuse(methodID, data, scriptList, kInvalidParameterError, "what is moved together is all rows or all columns, of one table");
		spans.push_back(span);
	}
	std::vector<Span> sorted(spans);
	std::sort(sorted.begin(), sorted.end(), ByFirst);
	const int32 lo = sorted[0].first;
	int32 hi = sorted[0].end;
	for (size_t i = 1; i < sorted.size(); ++i)
	{
		if (sorted[i].first > hi)
			return Refuse(methodID, data, scriptList, kInvalidParameterError, rows ? "the rows moved together are side by side - move the others in another call"
																				   : "the columns moved together are side by side - move the others in another call");
		hi = std::max(hi, sorted[i].end);
	}

	// Where they go: next to a row (for rows) or a column (for columns) of the same table, before or after it.
	ScriptData referenceData;
	InterfacePtr<IScript> reference((data->ExtractRequestData(p_KIDMCPReference, referenceData) == kSuccess
									 && referenceData.GetType() == ScriptData::s_object) ? referenceData.QueryObject() : nil);
	UIDRef referenceTable(nil, kInvalidUID);
	bool referenceRows = true;
	Span referenceSpan = { 0, 0 };
	if (reference == nil || !Read(reference, context, referenceTable, referenceRows, referenceSpan))
		return Refuse(methodID, data, scriptList, kInvalidParameterError, rows ? "give where they go: a row of the same table (table.rows[n])"
																			   : "give where they go: a column of the same table (table.columns[n])");
	if (referenceTable != table)
		return Refuse(methodID, data, scriptList, kInvalidParameterError, "the reference is of another table - rows and columns move within their table");
	if (referenceRows != rows)
		return Refuse(methodID, data, scriptList, kInvalidParameterError, rows ? "rows go next to a row (table.rows[n]), not a column"
																			   : "columns go next to a column (table.columns[n]), not a row");
	ScriptData positionData;
	PMString positionText;
	std::string position;
	if (data->ExtractRequestData(p_KIDMCPPosition, positionData) == kSuccess)
	{
		KIDMCPEnumWords::AsWord(positionData, KIDMCPEnumWords::kLocation);	// LocationOptions' BEFORE or AFTER, or the word as before
		if (positionData.GetPMString(positionText) == kSuccess)
			position = positionText.GetUTF8String();
	}
	for (size_t i = 0; i < position.size(); ++i)
		if (position[i] >= 'A' && position[i] <= 'Z')
			position[i] = static_cast<char>(position[i] - 'A' + 'a');
	if (position != "before" && position != "after")
		return Refuse(methodID, data, scriptList, kInvalidParameterError, "position is LocationOptions.BEFORE or LocationOptions.AFTER - or \"before\" or \"after\" - the reference");
	const bool before = (position == "before");
	const int32 to = before ? referenceSpan.first : referenceSpan.end - 1;
	if (!duplicate && to >= lo && to < hi)
		return Refuse(methodID, data, scriptList, kInvalidParameterError, rows ? "the reference is one of the rows being moved - give one outside them"
																			   : "the reference is one of the columns being moved - give one outside them");

	InterfacePtr<ITableModel> model(table, UseDefaultIID());
	InterfacePtr<ITableCommands> commands(model, UseDefaultIID());
	if (model == nil || commands == nil)
		return Refuse(methodID, data, scriptList, kFailure, "InDesign's table could not be had");
	// A TABLE IN A LOCKED STORY IS REFUSED (2026-11-07, found re-checking: InDesign's MoveRows moved the rows of a story locked
	//  with story.kesLocked - its commands do not look at the lock).
	InterfacePtr<ITableTextContainer> container(model, UseDefaultIID());
	InterfacePtr<ITextModel> story(container != nil ? container->QueryTextModel() : nil);
	if (story != nil && KIDMCPStoryLock::Held(::GetUIDRef(story)))
		return Refuse(methodID, data, scriptList, kObjectIsLockedError, KIDMCPStoryLock::HeldWords());
	// ROWS STAY IN THEIR PART OF THE TABLE (found re-checking, 2026-11-07): the command takes a body row moved before the header
	//  row INTO the header - it became a header row, silently - and a header row moved after a body row into the body, leaving the
	//  table with no header. The rows moved are of one part, and the reference row is of that part too.
	if (rows && (PartOf(model, lo) != PartOf(model, hi - 1) || PartOf(model, to) != PartOf(model, lo)))
		return Refuse(methodID, data, scriptList, kInvalidParameterError, "rows move within their part of the table - header, body or footer: the rows moved "
																			   "are of one part, and the reference is a row of that part");
	// A MERGED CELL ACROSS THE EDGE OF WHAT MOVES, OR ACROSS THE PLACE IT GOES, IS REFUSED HERE - not left to the command: the user
	//  interface asks ITableSuite::CanMoveRows (a selection's suite - a script's call has no selection to ask it of) before it moves.
	const int32 line = before ? to : to + 1;
	if (CrossedByMergedCell(model, rows, lo) || CrossedByMergedCell(model, rows, hi) || CrossedByMergedCell(model, rows, line))
		return Refuse(methodID, data, scriptList, kInvalidParameterError, rows ? "a merged cell spans the edge of the rows moved, or the place they go - unmerge it first"
																			   : "a merged cell spans the edge of the columns moved, or the place they go - unmerge it first");
	const int32 n = hi - lo;
	const Tables::ERelativePosition where = before ? Tables::eBefore : Tables::eAfter;
	const ErrorCode done = rows ? commands->MoveRows(model, GridArea(RowRange(lo, n), model->GetTotalCols()), to, where, duplicate ? kTrue : kFalse)
								: commands->MoveColumns(model, GridArea(model->GetTotalRows(), ColRange(lo, n)), to, where, duplicate ? kTrue : kFalse);
	if (done != kSuccess)
		return Refuse(methodID, data, scriptList, done, rows ? "InDesign could not move these rows there"
															 : "InDesign could not move these columns there");

	// Where each one is now (a duplicate's: its copy). Moved before a place below them, the rows above it close up by n.
	int32 start = 0;
	if (duplicate)
		start = before ? to : to + 1;
	else if (before)
		start = (to > lo) ? to - n : to;
	else
		start = (to >= hi) ? to + 1 - n : to + 1;
	for (size_t i = 0; i < scriptList.size(); ++i)
		data->AppendReturnData(scriptList[i], methodID, ScriptData(static_cast<int32>(start + (spans[i].first - lo))));
}

// End, KIDMCPTableMove.cpp.
