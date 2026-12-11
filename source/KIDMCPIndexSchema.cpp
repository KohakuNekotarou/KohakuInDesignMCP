//========================================================================================
//
//  KIDMCPIndexSchema.cpp
//
//  See KIDMCPIndexSchema.h. Nothing of the SDK: this file is also built outside InDesign (a test program).
//
//  THE READING IS IN RUST (2026-11-24): rust/kid-index, reached through rust/include/kid/kid_index.h - what a caller
//  writes for a table's objects and columns is read there, the default tables are made there and the SQL is worded
//  there. This file hands each question on and copies the answer out (KIDMCPRust.h). The C++ it replaced was held
//  against it answer by answer before it went (a test program).
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPIndexSchema.h"

#include "KIDMCPRust.h"
#include "kid/kid_index.h"

namespace
{
	/** A column out of an answer (kid_index.h says how one is laid out). */
	KIDMCPIndexSchema::Column ColumnOf(KIDMCPRust::Answer& answer)
	{
		KIDMCPIndexSchema::Column c;
		c.fName = answer.NextText();
		c.fPath = answer.NextText();
		c.fPosition = answer.NextFlag();
		const long long steps = answer.NextInt();
		for (long long s = 0; s < steps && answer.IntsLeft() >= 2; ++s)
		{
			KIDMCPIndexSchema::Step step;
			step.fName = answer.NextText();
			step.fHasIndex = answer.NextFlag();
			step.fIndex = answer.NextInt32();
			c.fSteps.push_back(step);
		}
		return c;
	}

	/** A table out of an answer. */
	KIDMCPIndexSchema::Table TableOf(KIDMCPRust::Answer& answer)
	{
		KIDMCPIndexSchema::Table t;
		t.fName = answer.NextText();
		t.fObjects = answer.NextText();
		t.fCustom = answer.NextFlag();
		const long long steps = answer.NextInt();
		const long long keys = answer.NextInt();
		const long long columns = answer.NextInt();
		for (long long i = 0; i < steps && answer.TextsLeft() > 0; ++i)
			t.fObjectSteps.push_back(answer.NextText());
		for (long long i = 0; i < keys && answer.TextsLeft() > 0; ++i)
			t.fKey.push_back(answer.NextText());
		for (long long i = 0; i < columns && answer.IntsLeft() >= 2; ++i)
			t.fColumns.push_back(ColumnOf(answer));
		return t;
	}
}


bool KIDMCPIndexSchema::ParseColumn(const std::string& text, Column& out, std::string& why)
{
	out = Column();
	KIDMCPRust::Answer answer(::kid_index_column(KIDMCPRust::Bytes(text), text.size()));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	out = ColumnOf(answer);
	return true;
}

bool KIDMCPIndexSchema::ParseObjects(const std::string& text, std::vector<std::string>& steps, std::string& why)
{
	steps.clear();
	KIDMCPRust::Answer answer(::kid_index_objects(KIDMCPRust::Bytes(text), text.size()));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	while (answer.TextsLeft() > 0)
		steps.push_back(answer.NextText());
	return true;
}

bool KIDMCPIndexSchema::IsTableName(const std::string& name, std::string& why)
{
	const KIDMCPRust::Answer answer(::kid_index_table_name(KIDMCPRust::Bytes(name), name.size()));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	return true;
}

bool KIDMCPIndexSchema::MakeTable(const std::string& name, const std::string& objects, const std::vector<std::string>& columns, Table& out, std::string& why)
{
	out = Table();
	KIDMCPRust::Strings given;
	for (size_t i = 0; i < columns.size(); ++i)
		given.Add(columns[i]);
	KIDMCPRust::Answer answer(::kid_index_make_table(KIDMCPRust::Bytes(name), name.size(), KIDMCPRust::Bytes(objects), objects.size(), given.Spans(),
													 given.Count(), given.Pool(), given.PoolSize()));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	out = TableOf(answer);
	return true;
}

const std::vector<KIDMCPIndexSchema::Table>& KIDMCPIndexSchema::Defaults()
{
	static std::vector<Table> tables;
	if (!tables.empty())
		return tables;
	KIDMCPRust::Answer answer(::kid_index_defaults());
	const long long count = answer.NextInt();
	for (long long i = 0; i < count && answer.IntsLeft() >= 4; ++i)
		tables.push_back(TableOf(answer));
	return tables;
}

std::vector<std::string> KIDMCPIndexSchema::ChangesSql(const Table& t)
{
	KIDMCPRust::Strings names;
	names.Add(t.fName);
	for (size_t i = 0; i < t.fKey.size(); ++i)
		names.Add(t.fKey[i]);
	for (size_t i = 0; i < t.fColumns.size(); ++i)
		names.Add(t.fColumns[i].fName);
	KIDMCPRust::Answer answer(::kid_index_changes_sql(names.Spans(), names.Count(), t.fKey.size(), names.Pool(), names.PoolSize()));
	std::vector<std::string> out;
	while (answer.TextsLeft() > 0)
		out.push_back(answer.NextText());
	return out;
}

std::string KIDMCPIndexSchema::KeepAsBeforeSql(const Table& t)
{
	const KIDMCPRust::Answer answer(::kid_index_keep_sql(KIDMCPRust::Bytes(t.fName), t.fName.size()));
	return answer.Text(0);
}

// End, KIDMCPIndexSchema.cpp.
