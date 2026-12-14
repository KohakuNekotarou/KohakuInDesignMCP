//========================================================================================
//
//  KIDMCPSqlite.cpp
//
//  See KIDMCPSqlite.h. Nothing of the SDK: this file is also built outside InDesign (a test program).
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPSqlite.h"

#include <windows.h>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <utility>

namespace
{
	// SQLite's C API as sqlite3.h declares it - only what is used, every handle opaque. The values are SQLite's documented ones.
	const int kOk = 0;
	const int kRow = 100;
	const int kDone = 101;
	const int kTypeInteger = 1;
	const int kTypeFloat = 2;
	const int kTypeText = 3;
	const int kTypeBlob = 4;
	const int kOpenReadWrite = 0x00000002;
	const int kOpenCreate = 0x00000004;
	const int kLimitAttached = 7;
	const int kLimitLength = 0;
	/** WHAT A STATEMENT MAY HOLD (2026-12-15). One value at most (SQLite's own default is 1,000,000,000 bytes - select
		randomblob(1000000000) was made and answered in InDesign), and the values the rows kept for an answer hold together:
		they were copied whole, up to 2,000 rows for the tool and 20,000 for a script, so a statement of a few lines could
		ask InDesign for gigabytes. The index's own values are a document's text, nowhere near either. */
	const int kMostValueBytes = 256 << 20;
	const size_t kMostKeptBytes = static_cast<size_t>(256) << 20;
	// The authorizer's answers and the action codes it is asked about.
	const int kAuthOk = 0;
	const int kAuthDeny = 1;
	const int kActionDelete = 9;
	const int kActionInsert = 18;
	const int kActionPragma = 19;
	const int kActionRead = 20;
	const int kActionSelect = 21;
	const int kActionTransaction = 22;
	const int kActionUpdate = 23;
	const int kActionAttach = 24;
	const int kActionDetach = 25;
	const int kActionAlterTable = 26;
	const int kActionReindex = 27;
	const int kActionAnalyze = 28;
	const int kActionCreateVTable = 29;
	const int kActionDropVTable = 30;
	const int kActionFunction = 31;
	const int kActionSavepoint = 32;
	const int kActionRecursive = 33;

	typedef void (*Destructor)(void*);
	const Destructor kTransient = reinterpret_cast<Destructor>(static_cast<intptr_t>(-1));		// SQLITE_TRANSIENT: SQLite copies the text

	struct Api
	{
		int (*initialize)() = nullptr;
		int (*open_v2)(const char*, void**, int, const char*) = nullptr;
		int (*close_v2)(void*) = nullptr;
		int (*exec)(void*, const char*, int (*)(void*, int, char**, char**), void*, char**) = nullptr;
		void (*free_)(void*) = nullptr;
		int (*prepare_v2)(void*, const char*, int, void**, const char**) = nullptr;
		int (*step)(void*) = nullptr;
		int (*reset)(void*) = nullptr;
		int (*finalize)(void*) = nullptr;
		int (*clear_bindings)(void*) = nullptr;
		int (*bind_parameter_count)(void*) = nullptr;
		int (*bind_null)(void*, int) = nullptr;
		int (*bind_int64)(void*, int, long long) = nullptr;
		int (*bind_double)(void*, int, double) = nullptr;
		int (*bind_text)(void*, int, const char*, int, Destructor) = nullptr;
		int (*column_count)(void*) = nullptr;
		const char* (*column_name)(void*, int) = nullptr;
		int (*column_type)(void*, int) = nullptr;
		long long (*column_int64)(void*, int) = nullptr;
		double (*column_double)(void*, int) = nullptr;
		const unsigned char* (*column_text)(void*, int) = nullptr;
		int (*column_bytes)(void*, int) = nullptr;
		const char* (*errmsg)(void*) = nullptr;
		int (*set_authorizer)(void*, int (*)(void*, int, const char*, const char*, const char*, const char*), void*) = nullptr;
		void (*progress_handler)(void*, int, int (*)(void*), void*) = nullptr;
		int (*stmt_readonly)(void*) = nullptr;
		const char* (*libversion)() = nullptr;
		int (*limit)(void*, int, int) = nullptr;
	};
	Api		gApi;
	bool	gLoaded = false;

	template <typename F>
	bool Bind(HMODULE module, const char* name, F& slot, std::string& why)
	{
		slot = reinterpret_cast<F>(::GetProcAddress(module, name));
		if (slot != nullptr)
			return true;
		why = std::string("sqlite3.dll has no ") + name;
		return false;
	}

	std::string Utf8(const std::wstring& wide)
	{
		if (wide.empty())
			return std::string();
		const int size = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
		if (size <= 0)
			return std::string();
		std::string out(static_cast<size_t>(size), '\0');
		::WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), &out[0], size, nullptr, nullptr);
		return out;
	}

	std::string Error(void* db)
	{
		const char* const text = (db != nullptr) ? gApi.errmsg(db) : nullptr;
		return std::string("SQLite: ") + (text != nullptr ? text : "an error");
	}

	KIDMCPSqlite::Value ColumnValue(void* stmt, int i)
	{
		switch (gApi.column_type(stmt, i))
		{
			case kTypeInteger:
				return KIDMCPSqlite::Value::Int(gApi.column_int64(stmt, i));
			case kTypeFloat:
				return KIDMCPSqlite::Value::Real(gApi.column_double(stmt, i));
			case kTypeText:
			{
				const unsigned char* const text = gApi.column_text(stmt, i);
				const int bytes = gApi.column_bytes(stmt, i);
				return KIDMCPSqlite::Value::Text(text != nullptr ? std::string(reinterpret_cast<const char*>(text), static_cast<size_t>(bytes)) : std::string());
			}
			case kTypeBlob:
				// (The index keeps no blob; a statement can make one - x'00', zeroblob(): said, not shown.)
				return KIDMCPSqlite::Value::Text("(a blob of " + std::to_string(gApi.column_bytes(stmt, i)) + " bytes)");
			default:
				return KIDMCPSqlite::Value::Null();
		}
	}

	int BindValue(void* stmt, int i, const KIDMCPSqlite::Value& v)
	{
		switch (v.fKind)
		{
			case KIDMCPSqlite::Value::kInt:
				return gApi.bind_int64(stmt, i, v.fInt);
			case KIDMCPSqlite::Value::kReal:
				return gApi.bind_double(stmt, i, v.fReal);
			case KIDMCPSqlite::Value::kText:
				return gApi.bind_text(stmt, i, v.fText.data(), static_cast<int>(v.fText.size()), kTransient);
			default:
				return gApi.bind_null(stmt, i);
		}
	}

	// ---- the guard of a caller's statement

	const char* const kOnlyReads = " - the index answers one statement that reads: SELECT, or WITH ... SELECT";

	struct Guard
	{
		bool		fSelect = false;
		std::string	fDenied;
	};

	std::string Lower(const char* text)
	{
		std::string out(text != nullptr ? text : "");
		for (size_t i = 0; i < out.size(); ++i)
			out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
		return out;
	}

	const char* WordFor(int action)
	{
		switch (action)
		{
			case kActionDelete:			return "DELETE";
			case kActionInsert:			return "INSERT";
			case kActionUpdate:			return "UPDATE";
			case kActionPragma:			return "PRAGMA";
			case kActionTransaction:	return "a transaction (BEGIN, COMMIT, ROLLBACK)";
			case kActionAttach:			return "ATTACH (the index reads and writes no file)";
			case kActionDetach:			return "DETACH";
			case kActionAlterTable:		return "ALTER TABLE";
			case kActionReindex:		return "REINDEX";
			case kActionAnalyze:		return "ANALYZE";
			case kActionSavepoint:		return "SAVEPOINT";
			case kActionCreateVTable:
			case kActionDropVTable:		return "a virtual table";
			default:					return (action >= 1 && action <= 17) ? "CREATE or DROP" : "this kind of statement";
		}
	}

	/** sqlite3_set_authorizer's callback while a caller's statement is prepared: what it may not do, denied. (What it reads is
		taken from its text - NamesIn: the authorizer does not name every table read.) */
	int Authorize(void* context, int action, const char*, const char* a2, const char*, const char*)
	{
		Guard* const guard = static_cast<Guard*>(context);
		switch (action)
		{
			case kActionSelect:
				guard->fSelect = true;
				return kAuthOk;
			case kActionRead:
			case kActionRecursive:
				return kAuthOk;
			case kActionFunction:
				if (Lower(a2) != "load_extension")
					return kAuthOk;
				if (guard->fDenied.empty())
					guard->fDenied = "load_extension()";
				return kAuthDeny;
			default:
				if (guard->fDenied.empty())
					guard->fDenied = WordFor(action);
				return kAuthDeny;
		}
	}

	bool AnythingIn(const char* text)
	{
		for (; text != nullptr && *text != '\0'; ++text)
			if (!std::isspace(static_cast<unsigned char>(*text)))
				return true;
		return false;
	}

	struct Clock
	{
		std::chrono::steady_clock::time_point	fDeadline;
		bool									fLate = false;
	};

	/** sqlite3_progress_handler's callback while a caller's statement runs: past its deadline, it is stopped. */
	int Progress(void* context)
	{
		Clock* const clock = static_cast<Clock*>(context);
		if (std::chrono::steady_clock::now() <= clock->fDeadline)
			return 0;
		clock->fLate = true;
		return 1;
	}
}


// ---- Value

KIDMCPSqlite::Value KIDMCPSqlite::Value::Null()
{
	return Value();
}

KIDMCPSqlite::Value KIDMCPSqlite::Value::Int(int64_t v)
{
	Value out;
	out.fKind = kInt;
	out.fInt = v;
	return out;
}

KIDMCPSqlite::Value KIDMCPSqlite::Value::Real(double v)
{
	Value out;
	out.fKind = kReal;
	out.fReal = v;
	return out;
}

KIDMCPSqlite::Value KIDMCPSqlite::Value::Text(const std::string& v)
{
	Value out;
	out.fKind = kText;
	out.fText = v;
	return out;
}



// ---- the library

bool KIDMCPSqlite::Load(const std::wstring& dll, std::string& why)
{
	if (gLoaded)
		return true;
	// (A library already loaded - by Python's _sqlite3 - from the same path is the same module: the same SQLite.)
	const HMODULE module = ::LoadLibraryExW(dll.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
	if (module == nullptr)
	{
		why = "SQLite could not be loaded from " + Utf8(dll) + " (Windows error " + std::to_string(::GetLastError()) + ")";
		return false;
	}
	Api api;
	gApi = api;
	const bool all = Bind(module, "sqlite3_initialize", gApi.initialize, why)
		&& Bind(module, "sqlite3_open_v2", gApi.open_v2, why) && Bind(module, "sqlite3_close_v2", gApi.close_v2, why)
		&& Bind(module, "sqlite3_exec", gApi.exec, why) && Bind(module, "sqlite3_free", gApi.free_, why)
		&& Bind(module, "sqlite3_prepare_v2", gApi.prepare_v2, why) && Bind(module, "sqlite3_step", gApi.step, why)
		&& Bind(module, "sqlite3_reset", gApi.reset, why) && Bind(module, "sqlite3_finalize", gApi.finalize, why)
		&& Bind(module, "sqlite3_clear_bindings", gApi.clear_bindings, why)
		&& Bind(module, "sqlite3_bind_parameter_count", gApi.bind_parameter_count, why)
		&& Bind(module, "sqlite3_bind_null", gApi.bind_null, why) && Bind(module, "sqlite3_bind_int64", gApi.bind_int64, why)
		&& Bind(module, "sqlite3_bind_double", gApi.bind_double, why) && Bind(module, "sqlite3_bind_text", gApi.bind_text, why)
		&& Bind(module, "sqlite3_column_count", gApi.column_count, why) && Bind(module, "sqlite3_column_name", gApi.column_name, why)
		&& Bind(module, "sqlite3_column_type", gApi.column_type, why) && Bind(module, "sqlite3_column_int64", gApi.column_int64, why)
		&& Bind(module, "sqlite3_column_double", gApi.column_double, why) && Bind(module, "sqlite3_column_text", gApi.column_text, why)
		&& Bind(module, "sqlite3_column_bytes", gApi.column_bytes, why) && Bind(module, "sqlite3_errmsg", gApi.errmsg, why)
		&& Bind(module, "sqlite3_set_authorizer", gApi.set_authorizer, why)
		&& Bind(module, "sqlite3_progress_handler", gApi.progress_handler, why)
		&& Bind(module, "sqlite3_stmt_readonly", gApi.stmt_readonly, why) && Bind(module, "sqlite3_libversion", gApi.libversion, why)
		&& Bind(module, "sqlite3_limit", gApi.limit, why);
	if (!all)
	{
		gApi = api;
		return false;
	}
	// INITIALIZED BY HAND (2026-11-17, measured): CPython's sqlite3.dll does not initialize itself - sqlite3_open_v2 ended the
	//  process before sqlite3_initialize was called, and opened at once after it (a test program). Python's _sqlite3 calls
	//  it as it is imported; calling it again is nothing.
	const int initialized = gApi.initialize();
	if (initialized != kOk)
	{
		why = "SQLite could not initialize itself (" + std::to_string(initialized) + ")";
		gApi = api;
		return false;
	}
	gLoaded = true;		// (never unloaded: a database may be open until the process ends)
	return true;
}

bool KIDMCPSqlite::Loaded()
{
	return gLoaded;
}

std::string KIDMCPSqlite::Version()
{
	const char* const v = gLoaded ? gApi.libversion() : nullptr;
	return v != nullptr ? std::string(v) : std::string();
}

std::string KIDMCPSqlite::Quoted(const std::string& name)
{
	std::string out("\"");
	for (size_t i = 0; i < name.size(); ++i)
	{
		if (name[i] == '"')
			out += '"';
		out += name[i];
	}
	return out + "\"";
}


// ---- Db

KIDMCPSqlite::Db::Db() : fDb(nullptr)
{
}

KIDMCPSqlite::Db::~Db()
{
	if (fDb != nullptr && gLoaded)
		gApi.close_v2(fDb);		// (_v2: a statement not yet finalized keeps it until it is)
}

bool KIDMCPSqlite::Db::Open(std::string& why)
{
	if (!gLoaded)
	{
		why = "SQLite is not loaded";
		return false;
	}
	if (fDb != nullptr)
		return true;
	void* db = nullptr;
	if (gApi.open_v2(":memory:", &db, kOpenReadWrite | kOpenCreate, nullptr) != kOk)
	{
		why = "SQLite could not open a database in memory: " + Error(db);
		if (db != nullptr)
			gApi.close_v2(db);
		return false;
	}
	fDb = db;
	if (!Exec("attach database ':memory:' as before; attach database ':memory:' as meta", why))
	{
		gApi.close_v2(fDb);
		fDb = nullptr;
		return false;
	}
	gApi.limit(fDb, kLimitAttached, 2);		// these two and no third, whatever gets past the guard
	gApi.limit(fDb, kLimitLength, kMostValueBytes);
	return true;
}

bool KIDMCPSqlite::Db::Exec(const std::string& sql, std::string& why)
{
	if (fDb == nullptr)
	{
		why = "no database";
		return false;
	}
	char* error = nullptr;
	if (gApi.exec(fDb, sql.c_str(), nullptr, nullptr, &error) == kOk)
		return true;
	why = std::string("SQLite: ") + (error != nullptr ? error : gApi.errmsg(fDb));
	if (error != nullptr)
		gApi.free_(error);
	return false;
}

bool KIDMCPSqlite::Db::Replace(const std::string& schema, const std::string& table, const std::vector<std::string>& columns,
							   const std::vector<std::vector<Value> >& rows, std::string& why)
{
	if (fDb == nullptr)
	{
		why = "no database";
		return false;
	}
	if (columns.empty())
	{
		why = "a table needs a column";
		return false;
	}
	const std::string name = Quoted(schema) + "." + Quoted(table);
	// The columns it has now, if it is there.
	std::vector<std::string> now;
	bool there = false;
	{
		void* stmt = nullptr;
		const std::string probe = "select * from " + name + " limit 0";
		if (gApi.prepare_v2(fDb, probe.c_str(), -1, &stmt, nullptr) == kOk && stmt != nullptr)
		{
			there = true;
			const int n = gApi.column_count(stmt);
			for (int i = 0; i < n; ++i)
			{
				const char* const c = gApi.column_name(stmt, i);
				now.push_back(c != nullptr ? c : "");
			}
		}
		if (stmt != nullptr)
			gApi.finalize(stmt);
	}
	if (!there || now != columns)
	{
		std::string create = "drop table if exists " + name + "; create table " + name + " (";
		for (size_t i = 0; i < columns.size(); ++i)
			create += (i ? ", " : "") + Quoted(columns[i]);
		if (!Exec(create + ")", why))
			return false;
	}
	if (!Exec("begin", why))
		return false;
	bool ok = Exec("delete from " + name, why);
	void* insert = nullptr;
	if (ok)
	{
		std::string sql = "insert into " + name + " values (";
		for (size_t i = 0; i < columns.size(); ++i)
			sql += i ? ", ?" : "?";
		if (gApi.prepare_v2(fDb, (sql + ")").c_str(), -1, &insert, nullptr) != kOk || insert == nullptr)
		{
			why = Error(fDb);
			ok = false;
		}
	}
	for (size_t r = 0; ok && r < rows.size(); ++r)
	{
		if (rows[r].size() != columns.size())
		{
			why = "row " + std::to_string(r) + " has " + std::to_string(rows[r].size()) + " value(s) for " + std::to_string(columns.size()) + " column(s)";
			ok = false;
			break;
		}
		for (size_t c = 0; ok && c < columns.size(); ++c)
			if (BindValue(insert, static_cast<int>(c) + 1, rows[r][c]) != kOk)
			{
				why = Error(fDb);
				ok = false;
			}
		if (ok && gApi.step(insert) != kDone)
		{
			why = Error(fDb);
			ok = false;
		}
		gApi.reset(insert);
		gApi.clear_bindings(insert);
	}
	if (insert != nullptr)
		gApi.finalize(insert);
	if (!ok)
	{
		std::string ignored;
		Exec("rollback", ignored);
		return false;
	}
	return Exec("commit", why);
}

bool KIDMCPSqlite::Db::Rows(const std::string& sql, std::vector<std::vector<Value> >& out, std::string& why)
{
	out.clear();
	if (fDb == nullptr)
	{
		why = "no database";
		return false;
	}
	void* stmt = nullptr;
	if (gApi.prepare_v2(fDb, sql.c_str(), -1, &stmt, nullptr) != kOk || stmt == nullptr)
	{
		why = (stmt == nullptr && gApi.errmsg(fDb) == nullptr) ? std::string("there is no statement in it") : Error(fDb);
		if (stmt != nullptr)
			gApi.finalize(stmt);
		return false;
	}
	const int n = gApi.column_count(stmt);
	int rc = kOk;
	while ((rc = gApi.step(stmt)) == kRow)
	{
		std::vector<Value> row;
		row.reserve(static_cast<size_t>(n));
		for (int i = 0; i < n; ++i)
			row.push_back(ColumnValue(stmt, i));
		out.push_back(row);
	}
	if (rc != kDone)
		why = Error(fDb);
	gApi.finalize(stmt);
	return rc == kDone;
}

std::unique_ptr<KIDMCPSqlite::Statement> KIDMCPSqlite::Db::PrepareRead(const std::string& sql, std::set<std::string>& names, std::string& why)
{
	names.clear();
	if (fDb == nullptr)
	{
		why = "no database";
		return nullptr;
	}
	Guard guard;
	void* stmt = nullptr;
	const char* tail = nullptr;
	gApi.set_authorizer(fDb, &Authorize, &guard);
	const int rc = gApi.prepare_v2(fDb, sql.c_str(), -1, &stmt, &tail);
	gApi.set_authorizer(fDb, nullptr, nullptr);
	if (rc != kOk)
	{
		why = guard.fDenied.empty() ? Error(fDb) : "not allowed here: " + guard.fDenied + kOnlyReads;
		if (stmt != nullptr)
			gApi.finalize(stmt);
		return nullptr;
	}
	if (stmt == nullptr)
	{
		why = "there is no statement in it";
		return nullptr;
	}
	// ONE STATEMENT: what follows the first may be space or a comment - nothing that compiles, or fails to, as one of its own.
	if (AnythingIn(tail))
	{
		void* next = nullptr;
		const int rc2 = gApi.prepare_v2(fDb, tail, -1, &next, nullptr);
		const bool another = rc2 != kOk || next != nullptr;
		if (next != nullptr)
			gApi.finalize(next);
		if (another)
		{
			gApi.finalize(stmt);
			why = "one statement at a time: something follows the first";
			return nullptr;
		}
	}
	// ONE THAT READS: a SELECT was seen, and SQLite calls it read-only (VACUUM INTO asks the authorizer nothing: no SELECT).
	if (!guard.fSelect || gApi.stmt_readonly(stmt) == 0)
	{
		gApi.finalize(stmt);
		why = std::string("not allowed here: ") + (guard.fDenied.empty() ? "a statement that is no SELECT" : guard.fDenied) + kOnlyReads;
		return nullptr;
	}
	names = NamesIn(sql);
	return std::unique_ptr<Statement>(new Statement(fDb, stmt));
}

std::set<std::string> KIDMCPSqlite::NamesIn(const std::string& sql)
{
	std::set<std::string> out;
	const size_t n = sql.size();
	size_t i = 0;
	while (i < n)
	{
		const unsigned char c = static_cast<unsigned char>(sql[i]);
		// A comment: to the end of the line, or to its close.
		if (c == '-' && i + 1 < n && sql[i + 1] == '-')
		{
			while (i < n && sql[i] != '\n')
				++i;
			continue;
		}
		if (c == '/' && i + 1 < n && sql[i + 1] == '*')
		{
			const size_t close = sql.find("*/", i + 2);
			i = (close == std::string::npos) ? n : close + 2;
			continue;
		}
		// A string literal: no name in it ('' is a quote inside one).
		if (c == '\'')
		{
			++i;
			while (i < n)
			{
				if (sql[i] == '\'')
				{
					if (i + 1 < n && sql[i + 1] == '\'')
					{
						i += 2;
						continue;
					}
					++i;
					break;
				}
				++i;
			}
			continue;
		}
		// A quoted name: "a ""b""", [a b], `a b`.
		if (c == '"' || c == '[' || c == '`')
		{
			const char close = (c == '[') ? ']' : static_cast<char>(c);
			std::string name;
			++i;
			while (i < n)
			{
				if (sql[i] == close)
				{
					if (close != ']' && i + 1 < n && sql[i + 1] == close)
					{
						name += close;
						i += 2;
						continue;
					}
					++i;
					break;
				}
				name += sql[i];
				++i;
			}
			out.insert(Lower(name.c_str()));
			continue;
		}
		// A bare name, or a number (a word that begins with a digit, or a point and a digit).
		if (std::isalnum(c) || c == '_' || c == '$' || c >= 0x80)
		{
			const size_t begin = i;
			while (i < n)
			{
				const unsigned char d = static_cast<unsigned char>(sql[i]);
				if (!(std::isalnum(d) || d == '_' || d == '$' || d >= 0x80))
					break;
				++i;
			}
			if (!std::isdigit(c))
				out.insert(Lower(sql.substr(begin, i - begin).c_str()));
			continue;
		}
		++i;
	}
	return out;
}


// ---- Statement

KIDMCPSqlite::Statement::~Statement()
{
	if (fStmt != nullptr && gLoaded)
		gApi.finalize(fStmt);
}

bool KIDMCPSqlite::Statement::Run(const std::vector<Value>& parameters, int seconds, size_t maxRows, std::vector<std::string>& columns,
								  std::vector<std::vector<Value> >& rows, size_t& total, std::string& why)
{
	columns.clear();
	rows.clear();
	total = 0;
	gApi.reset(fStmt);
	gApi.clear_bindings(fStmt);
	const int wanted = gApi.bind_parameter_count(fStmt);
	if (static_cast<size_t>(wanted) != parameters.size())
	{
		why = "the statement has " + std::to_string(wanted) + " parameter(s) (?) and " + std::to_string(parameters.size()) + " value(s) were given";
		return false;
	}
	for (int i = 0; i < wanted; ++i)
		if (BindValue(fStmt, i + 1, parameters[static_cast<size_t>(i)]) != kOk)
		{
			why = Error(fDb);
			return false;
		}
	const int n = gApi.column_count(fStmt);
	for (int i = 0; i < n; ++i)
	{
		const char* const name = gApi.column_name(fStmt, i);
		columns.push_back(name != nullptr ? name : "");
	}
	const int limit = (std::max)(seconds, 1);
	Clock clock;
	clock.fDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(limit);
	gApi.progress_handler(fDb, 1000, &Progress, &clock);
	int rc = kOk;
	size_t kept = 0;			// the bytes of the values the kept rows hold (kMostKeptBytes)
	bool tooMuch = false;
	while ((rc = gApi.step(fStmt)) == kRow)
	{
		if (rows.size() < maxRows)
		{
			std::vector<Value> row;
			row.reserve(static_cast<size_t>(n));
			for (int i = 0; i < n; ++i)
			{
				row.push_back(ColumnValue(fStmt, i));
				kept += row.back().fText.size();
			}
			rows.push_back(std::move(row));
			if (kept > kMostKeptBytes)
			{
				tooMuch = true;
				break;
			}
		}
		++total;
	}
	gApi.progress_handler(fDb, 0, nullptr, nullptr);
	const std::string error = (rc == kDone) ? std::string() : Error(fDb);
	gApi.reset(fStmt);
	if (tooMuch)
	{
		const size_t rowsKept = rows.size();
		rows.clear();
		why = "the rows held more than " + std::to_string(kMostKeptBytes >> 20) + " MiB of values by row " + std::to_string(rowsKept)
			+ " and the statement was stopped - ask for fewer rows, or a part of each value: substr(text, 1, 1000), length(text)";
		return false;
	}
	if (rc == kDone)
		return true;
	why = clock.fLate ? "the statement took longer than " + std::to_string(limit) + " s and was stopped" : error;
	return false;
}

// End, KIDMCPSqlite.cpp.
