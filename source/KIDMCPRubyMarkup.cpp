//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP)
//
//  Building and parsing the ruby tool's HTML5 notation. WHY it is this notation, and what was
//  measured to arrive at it, is in KIDMCPRubyMarkup.h.
//
//  THE MECHANICS ARE IN RUST (2026-11-24): rust/kid-ruby, reached through rust/include/kid/kid_ruby.h.
//   What a caller typed is read there; this file hands each question on and copies the answer out
//   (KIDMCPRust.h). The C++ it replaced was held against it answer by answer before it went
//   (a test program).
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Project includes:
#include "KIDMCPRubyMarkup.h"

#include "KIDMCPRust.h"
#include "kid/kid_ruby.h"

namespace KIDMCPRubyMarkup
{

/* CountChars
*/
int CountChars(const std::string& utf8)
{
	return ::kid_ruby_count_chars(KIDMCPRust::Bytes(utf8), utf8.size());
}


/* Build
*/
std::string Build(const std::string& text, const std::vector<Run>& runs)
{
	std::vector<int32_t> numbers;
	numbers.reserve(runs.size() * 3);
	KIDMCPRust::Strings readings;
	for (size_t i = 0; i < runs.size(); ++i)
	{
		numbers.push_back(runs[i].fAt);
		numbers.push_back(runs[i].fLen);
		numbers.push_back(runs[i].fGroup ? 1 : 0);
		readings.Add(runs[i].fReading);
	}
	const KIDMCPRust::Answer answer(::kid_ruby_build(KIDMCPRust::Bytes(text), text.size(), numbers.empty() ? nullptr : &numbers[0], readings.Spans(),
													 runs.size(), readings.Pool(), readings.PoolSize()));
	return answer.Text(0);
}


/* Parse
*/
bool Parse(const std::string& markup, std::string& text, std::vector<Run>& runs,
		   std::string& error)
{
	text.clear();
	runs.clear();
	error.clear();

	KIDMCPRust::Answer answer(::kid_ruby_parse(KIDMCPRust::Bytes(markup), markup.size()));
	text = answer.NextText();
	while (answer.IntsLeft() >= 3)
	{
		Run run;
		run.fAt = answer.NextInt32();
		run.fLen = answer.NextInt32();
		run.fGroup = answer.NextFlag();
		run.fReading = answer.NextText();
		runs.push_back(run);
	}
	if (!answer.Ok())
	{
		error = answer.Why();
		return false;
	}
	return true;
}


/* SplitNumbered
*/
bool SplitNumbered(const std::string& payload, std::vector<Numbered>& out, std::string& error)
{
	out.clear();
	error.clear();

	KIDMCPRust::Answer answer(::kid_ruby_split(KIDMCPRust::Bytes(payload), payload.size()));
	while (answer.IntsLeft() >= 1)
	{
		const int index = answer.NextInt32();
		out.push_back(Numbered(index, answer.NextText()));
	}
	if (!answer.Ok())
	{
		error = answer.Why();
		return false;
	}
	return true;
}

}	// namespace KIDMCPRubyMarkup

// End, KIDMCPRubyMarkup.cpp.
