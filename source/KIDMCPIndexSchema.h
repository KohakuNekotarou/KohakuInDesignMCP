//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the document index's tables: what each holds, written as DOM paths (2026-11-17).
//
//  A TABLE'S OBJECTS are steps from the document separated by "/": a property that holds objects ("allPageItems") or a
//   collection by its plural name ("stories/paragraphs"). A COLUMN is a path from the row's object: steps separated by ".";
//   "[n]" takes an element of a list (n < 0 counts from the end); "length" of a list is its count; "class" is the DOM's class
//   name; "#" alone is the row's position under its parent in the objects' last step. Written "path" - its name is then the
//   path with "." as "_" and "[n]" as "_n" ("_m1" for [-1]) - or "name=path".
//  THE DEFAULT TABLES are the design's; every name in
//   them is in the 21.0 type library, and every column name can be written bare in a statement (measured: group, index, order
//   and values cannot - a style's group is "style_group").
//  NOTHING OF THE SDK: built and tested outside InDesign too (a test program). KIDMCPIndex reads the tables.
//
//========================================================================================

#ifndef __KIDMCPIndexSchema_h__
#define __KIDMCPIndexSchema_h__

#include <string>
#include <vector>

namespace KIDMCPIndexSchema
{
	/** One step of a column's path. */
	struct Step
	{
		std::string	fName;				///< a property's DOM name, or "class", or "length"
		bool		fHasIndex = false;	///< "[n]" follows it
		int			fIndex = 0;			///< n; below 0 counts from the end
	};

	struct Column
	{
		std::string			fName;		///< its name in SQL
		std::string			fPath;		///< as written
		std::vector<Step>	fSteps;
		bool				fPosition = false;	///< "#": the row's position under its parent
	};

	struct Table
	{
		std::string					fName;
		std::string					fObjects;		///< as written: "stories/paragraphs"
		std::vector<std::string>	fObjectSteps;
		std::vector<std::string>	fKey;			///< the names of its key columns
		std::vector<Column>			fColumns;
		bool						fCustom = false;
		/** (2026-12-02) Read by a reader of its own in C++, not through DOM paths - its columns' paths are their names (the notes
			table, KIDMCPIndexNotes: the DOM leaves out a table cell's and hidden text's notes). */
		bool						fNative = false;
	};

	/** The default tables, in the design's order. */
	const std::vector<Table>& Defaults();

	bool ParseColumn(const std::string& text, Column& out, std::string& why);
	bool ParseObjects(const std::string& text, std::vector<std::string>& steps, std::string& why);
	/** A table's name: a letter or "_" and then letters, digits or "_", at most 64; not meta, before, main, temp, sqlite_... */
	bool IsTableName(const std::string& name, std::string& why);
	/** A table a caller defines: the key is its first column. */
	bool MakeTable(const std::string& name, const std::string& objects, const std::vector<std::string>& columns, Table& out, std::string& why);

	/** The statements that put this table's differences into meta.changes (tbl, key, col, before, now) - from before.<table> to
		main.<table>: the rows added and removed ("(added)" / "(removed)" in col), and each other column whose value is not the
		same (IS NOT). The table's old differences go first. Both tables must have its columns. */
	std::vector<std::string> ChangesSql(const Table& table);

	/** The statement that keeps this table as it is now as before.<table>. */
	std::string KeepAsBeforeSql(const Table& table);
}

#endif // __KIDMCPIndexSchema_h__

// End, KIDMCPIndexSchema.h.
