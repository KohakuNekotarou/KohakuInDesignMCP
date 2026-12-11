//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - SQLite, bound from the sqlite3.dll of the CPython this plug-in carries (2026-11-17).
//
//  WHY: the document index (KIDMCPIndex) keeps a document's numbers as tables in memory, asked in SQL. InDesign carries no
//   SQLite; KIDMCP always ships CPython's embeddable package beside its .pln, and sqlite3.dll is in it - the library Python's
//   sqlite3 module uses, bound here by name the way CPython itself is (KIDMCPPython).
//  NOTHING OF THE SDK: built and tested outside InDesign too (a test program).
//  NOTHING ON DISK: every database is ":memory:", the schemas "before" and "meta" attached as ":memory:", and no more may be
//   attached. A caller's statement (PrepareRead) is guarded: one statement, one that reads - the authorizer lets SELECT, READ,
//   FUNCTION (not load_extension) and RECURSIVE through and denies the rest (ATTACH, PRAGMA, every write; VACUUM INTO asks it
//   nothing and is no SELECT, so it is refused as well) - and its run stops at a time limit. What it reads is NamesIn's.
//  ONE THREAD AT A TIME for a Db (KIDMCPIndex keeps them on the main thread).
//
//========================================================================================

#ifndef __KIDMCPSqlite_h__
#define __KIDMCPSqlite_h__

#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace KIDMCPSqlite
{
	/** One value of a cell: SQLite's four kinds the index uses. */
	struct Value
	{
		enum Kind { kNull, kInt, kReal, kText };
		Kind		fKind = kNull;
		int64_t		fInt = 0;
		double		fReal = 0.0;
		std::string	fText;		///< UTF-8

		static Value Null();
		static Value Int(int64_t v);
		static Value Real(double v);
		static Value Text(const std::string& v);
	};

	/** Binds the library, once: later calls answer as the first did. @param dll IN the full path of sqlite3.dll. */
	bool Load(const std::wstring& dll, std::string& why);
	/** The folder the scripts-only edition carries sqlite3.dll in: KohakuInDesignMCP-sqlite beside its .pln - or "" when this
		module's own path cannot be read. (The MCP edition loads the one in its Python's folder.) */
	std::wstring OwnFolder();
	bool Loaded();
	/** SQLite's version ("3.50.4"), "" before Load. */
	std::string Version();

	class Statement;

	/** One database in memory, with the schemas "before" and "meta". */
	class Db
	{
	public:
		Db();
		~Db();
		bool Open(std::string& why);
		bool IsOpen() const { return fDb != nullptr; }
		/** KIDMCP's own statements, unguarded (several, separated by ";"). */
		bool Exec(const std::string& sql, std::string& why);
		/** A table made to hold these rows: created - or created again when its columns are not these - then emptied and filled in
			one transaction. Every row has one value for each column. */
		bool Replace(const std::string& schema, const std::string& table, const std::vector<std::string>& columns,
					 const std::vector<std::vector<Value> >& rows, std::string& why);
		/** KIDMCP's own read of one statement, every row. */
		bool Rows(const std::string& sql, std::vector<std::vector<Value> >& out, std::string& why);
		/** A caller's statement, guarded. @param names OUT NamesIn(sql): what KIDMCPIndex reads again before it runs - every
			identifier the text holds. nullptr, and why, when it is refused or does not compile. */
		std::unique_ptr<Statement> PrepareRead(const std::string& sql, std::set<std::string>& names, std::string& why);

	private:
		Db(const Db&);
		Db& operator=(const Db&);
		void*	fDb;		///< sqlite3*
	};

	/** A caller's statement, prepared and checked; run as often as wanted. */
	class Statement
	{
	public:
		~Statement();
		/** Runs it. @param parameters IN one for each "?" of it. @param seconds IN its run stops after this long.
			@param maxRows IN at most this many rows are kept; `total` counts all of them. */
		bool Run(const std::vector<Value>& parameters, int seconds, size_t maxRows, std::vector<std::string>& columns,
				 std::vector<std::vector<Value> >& rows, size_t& total, std::string& why);

	private:
		friend class Db;
		Statement(void* db, void* stmt) : fDb(db), fStmt(stmt) {}
		Statement(const Statement&);
		Statement& operator=(const Statement&);
		void*	fDb;		///< sqlite3*, the connection it was prepared on (closed with sqlite3_close_v2: it waits for this)
		void*	fStmt;		///< sqlite3_stmt*
	};

	/** How a name is written in SQL: in double quotes, a double quote doubled. */
	std::string Quoted(const std::string& name);

	/** Every identifier in a statement's text, lower-cased - bare, "quoted", [bracketed] or `backticked` - and nothing inside a
		string literal or a comment. WHAT A STATEMENT READS IS TAKEN FROM ITS TEXT, NOT FROM THE AUTHORIZER (2026-11-17, measured
		in a test program): SQLite's authorizer named the table of "select count(*) from t" with no schema, and never named
		"u" of "select * from t join before.u using (a)". A name that is no table only reads a table again for nothing; a table
		missed would answer from what it held before. */
	std::set<std::string> NamesIn(const std::string& sql);
}

#endif // __KIDMCPSqlite_h__

// End, KIDMCPSqlite.h.
