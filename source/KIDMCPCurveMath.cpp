//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the arithmetic of paths. See KIDMCPCurveMath.h.
//
//  THE ARITHMETIC IS THE RUST PART'S (rust/kid-formula, its curve; 2026-11-24). This file hands every question on through
//   rust/include/kid/kid_curve.h and turns the answer back into the header's own types (KIDMCPRustPaths.h): paths go
//   across as two lists of numbers and come back the same way.
//
//  A CURVE, A FIELD OR A RULE IS THE CALLER'S FUNCTION, and the Rust part calls it back through the functions below.
//   Nothing may be thrown through the Rust part: what the caller's function throws is caught here and kept, the Rust
//   part is told "no point" for the rest of the question, and it is thrown again when the question has come back.
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPCurveMath.h"

#include "KIDMCPRustPaths.h"

#include <limits>

namespace
{

using KIDMCPCurveMath::Pt;
using KIDMCPRust::Called;
using KIDMCPRust::PathLists;
using KIDMCPRust::PathsAnswered;
using KIDMCPRust::TakeLines;
using KIDMCPRust::TakePaths;

int32_t CurveAt(void* context, double t, double* x, double* y)
{
	Called<KIDMCPCurveMath::Curve>* const called = static_cast<Called<KIDMCPCurveMath::Curve>*>(context);
	if (called->thrown)
		return 0;
	try
	{
		Pt point(*x, *y);
		const bool has = called->function(t, point);
		*x = point.x;
		*y = point.y;
		return has ? 1 : 0;
	}
	catch (...)
	{
		called->thrown = std::current_exception();
		return 0;
	}
}

double FieldAt(void* context, double x, double y)
{
	Called<KIDMCPCurveMath::Field>* const called = static_cast<Called<KIDMCPCurveMath::Field>*>(context);
	if (called->thrown)
		return std::numeric_limits<double>::quiet_NaN();
	try
	{
		return called->function(x, y);
	}
	catch (...)
	{
		called->thrown = std::current_exception();
		return std::numeric_limits<double>::quiet_NaN();
	}
}

int32_t MoverAt(void* context, double x, double y, double u, size_t path, double* movedX, double* movedY)
{
	Called<KIDMCPCurveMath::Mover>* const called = static_cast<Called<KIDMCPCurveMath::Mover>*>(context);
	if (called->thrown)
		return 0;
	try
	{
		Pt moved(*movedX, *movedY);
		const bool has = called->function(x, y, u, path, moved);
		*movedX = moved.x;
		*movedY = moved.y;
		return has ? 1 : 0;
	}
	catch (...)
	{
		called->thrown = std::current_exception();
		return 0;
	}
}

int32_t WidthAt(void* context, double u, double s, size_t path, double* width)
{
	Called<KIDMCPCurveMath::Width>* const called = static_cast<Called<KIDMCPCurveMath::Width>*>(context);
	if (called->thrown)
		return 0;
	try
	{
		return called->function(u, s, path, *width) ? 1 : 0;
	}
	catch (...)
	{
		called->thrown = std::current_exception();
		return 0;
	}
}

/** An answer that came of calling the caller's function back: what that function threw is thrown on (the answer given
	back first), and otherwise the paths made are ADDED to `out`, with `why` when it is a "no". */
template <class Function>
bool PathsCalledBack(KidAnswer* given, const Called<Function>& called, KIDMCPCurveMath::Paths& out, std::string& why)
{
	if (called.thrown)
		::kid_free(given);
	called.Rethrow();
	return PathsAnswered(given, out, why);
}

}	// anonymous namespace

namespace KIDMCPCurveMath
{

bool Fit(const Curve& curve, double from, double to, double tolerance, size_t mostKnots, Paths& out, std::string& why, bool* tooMany)
{
	if (tooMany != nullptr)
		*tooMany = false;
	Called<Curve> called(curve);
	KIDMCPRust::Answer answer(::kid_curve_fit(&CurveAt, &called, from, to, tolerance, mostKnots));
	called.Rethrow();
	const bool many = answer.NextFlag();
	if (tooMany != nullptr)
		*tooMany = many;
	TakePaths(answer, out);
	if (answer.Ok())
		return true;
	why = answer.Why();
	return false;
}

bool TraceLines(const Field& field, double left, double bottom, double right, double top, Polylines& out, std::string& why)
{
	Called<Field> called(field);
	KIDMCPRust::Answer answer(::kid_curve_trace_lines(&FieldAt, &called, left, bottom, right, top));
	called.Rethrow();
	TakeLines(answer, out);
	if (answer.Ok())
		return true;
	why = answer.Why();
	return false;
}

bool FitTraced(const Field& field, const Polylines& lines, double tolerance, size_t mostKnots, Paths& out, std::string& why)
{
	Called<Field> called(field);
	PathLists given(lines);
	return PathsCalledBack(::kid_curve_fit_traced(&FieldAt, &called, given.Get(), tolerance, mostKnots), called, out, why);
}

void FromPolylines(const Polylines& lines, Paths& out)
{
	PathLists given(lines);
	std::string why;
	(void)PathsAnswered(::kid_curve_from_polylines(given.Get()), out, why);
}

bool WholeFold(double value, int& fold, std::string& why)
{
	KIDMCPRust::Answer answer(::kid_curve_whole_fold(value));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	fold = answer.NextInt32();
	return true;
}

bool Repeat(const Paths& paths, int fold, bool mirror, size_t mostKnots, Paths& out, std::string& why)
{
	PathLists given(paths);
	return PathsAnswered(::kid_curve_repeat(given.Get(), fold, mirror ? 1 : 0, mostKnots), out, why);
}

bool Bounds(const Paths& paths, double& left, double& top, double& right, double& bottom)
{
	PathLists given(paths);
	KIDMCPRust::Answer answer(::kid_curve_bounds(given.Get()));
	if (!answer.Ok())
		return false;
	left = answer.NextReal();
	top = answer.NextReal();
	right = answer.NextReal();
	bottom = answer.NextReal();
	return true;
}

double Length(const Path& path)
{
	PathLists given(path);
	KIDMCPRust::Answer answer(::kid_curve_lengths(given.Get()));
	return answer.NextReal();
}

double Length(const Paths& paths)
{
	PathLists given(paths);
	KIDMCPRust::Answer answer(::kid_curve_lengths(given.Get()));
	double total = 0.0;
	while (answer.RealsLeft() > 0)
		total += answer.NextReal();
	return total;
}

void Part(const Paths& whole, double from, double to, bool together, Paths& out)
{
	out.clear();
	PathLists given(whole);
	std::string why;
	(void)PathsAnswered(::kid_curve_part(given.Get(), from, to, together ? 1 : 0), out, why);
}

void PointsAlong(const Paths& paths, size_t count, std::vector<Place>& out)
{
	out.clear();
	PathLists given(paths);
	KIDMCPRust::Answer answer(::kid_curve_points_along(given.Get(), count));
	out.reserve(answer.Reals() / 3);
	while (answer.RealsLeft() >= 3)
	{
		Place place;
		place.x = answer.NextReal();
		place.y = answer.NextReal();
		place.angle = answer.NextReal();
		out.push_back(place);
	}
}

bool Round(const Paths& paths, double radius, double tolerance, size_t mostKnots, Paths& out, std::string& why)
{
	PathLists given(paths);
	return PathsAnswered(::kid_curve_round(given.Get(), radius, tolerance, mostKnots), out, why);
}

bool Warp(const Paths& paths, const Mover& move, double tolerance, size_t mostKnots, Paths& out, std::string& why)
{
	Called<Mover> called(move);
	PathLists given(paths);
	return PathsCalledBack(::kid_curve_warp(given.Get(), &MoverAt, &called, tolerance, mostKnots), called, out, why);
}

bool Taper(const Paths& paths, const Width& width, double tolerance, size_t mostKnots, Paths& out, std::string& why)
{
	Called<Width> called(width);
	PathLists given(paths);
	return PathsCalledBack(::kid_curve_taper(given.Get(), &WidthAt, &called, tolerance, mostKnots), called, out, why);
}

bool Morph(const Paths& first, const Paths& second, double amount, size_t mostKnots, Paths& out, std::string& why)
{
	PathLists a(first), b(second);
	return PathsAnswered(::kid_curve_morph(a.Get(), b.Get(), amount, mostKnots), out, why);
}

uint64_t Hash(const Paths& paths)
{
	PathLists given(paths);
	KIDMCPRust::Answer answer(::kid_curve_hash(given.Get()));
	return static_cast<uint64_t>(answer.NextInt());
}

std::string Pack(const Paths& paths)
{
	PathLists given(paths);
	KIDMCPRust::Answer answer(::kid_curve_pack(given.Get()));
	return answer.Text(0);
}

bool Unpack(const std::string& text, Paths& paths)
{
	paths.clear();
	KIDMCPRust::Answer answer(::kid_curve_unpack(KIDMCPRust::Bytes(text), text.size()));
	if (!answer.Ok())
		return false;
	TakePaths(answer, paths);
	return true;
}

}	// namespace KIDMCPCurveMath

// End, KIDMCPCurveMath.cpp.
