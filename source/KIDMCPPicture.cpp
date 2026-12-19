//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - what a text draws, whichever kind it is: see KIDMCPPicture.h.
//
//  THE TEXT IS READ AND DRAWN BY THE RUST PART (rust/kid-formula, its picture; 2026-11-24): this file hands the question
//   on through rust/include/kid/kid_draw.h. The tolerance is the caller's function, called back once what is drawn has
//   been measured (KIDMCPRustPaths.h says how what it throws is kept and thrown on).
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPPicture.h"

#include "KIDMCPRustPaths.h"
#include "kid/kid_draw.h"

#include <limits>

namespace
{

using KIDMCPCurveMath::Paths;

typedef KIDMCPRust::Called<KIDMCPPicture::Tolerance> CalledTolerance;

double ToleranceAt(void* context, double width, double height)
{
	CalledTolerance* const called = static_cast<CalledTolerance*>(context);
	if (called->thrown)
		return std::numeric_limits<double>::quiet_NaN();
	try
	{
		return called->function(width, height);
	}
	catch (...)
	{
		called->thrown = std::current_exception();
		return std::numeric_limits<double>::quiet_NaN();
	}
}

}	// anonymous namespace

namespace KIDMCPPicture
{

bool Draw(const std::string& utf8, const Tolerance& tolerance, size_t mostKnots, std::vector<KIDMCPCurveMath::Paths>& levels, std::string& why)
{
	if (levels.empty())
		levels.resize(1);
	CalledTolerance called(tolerance);
	KIDMCPRust::Answer answer(::kid_picture_draw(KIDMCPRust::Bytes(utf8), utf8.size(), &ToleranceAt, &called, mostKnots, levels.size()));
	called.Rethrow();
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	// How many levels, and each level's paths: ADDED to the caller's.
	const long long count = answer.NextInt();
	for (size_t l = 0; l < levels.size() && static_cast<long long>(l) < count; ++l)
		KIDMCPRust::TakePaths(answer, levels[l]);
	return true;
}

bool Draw(const std::string& utf8, const Tolerance& tolerance, size_t mostKnots, KIDMCPCurveMath::Paths& out, std::string& why,
		  KIDMCPCurveMath::Paths* back)
{
	std::vector<Paths> levels((back != nullptr) ? 2 : 1);
	if (!Draw(utf8, tolerance, mostKnots, levels, why))
		return false;
	out.insert(out.end(), levels[0].begin(), levels[0].end());
	if (back != nullptr)
		back->insert(back->end(), levels[1].begin(), levels[1].end());
	return true;
}

}	// namespace KIDMCPPicture

// End, KIDMCPPicture.cpp.
