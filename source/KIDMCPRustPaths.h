//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - HOW PATHS GO TO THE RUST PARTS AND COME BACK (2026-11-24).
//
//  The arithmetic of paths and what draws with it is the Rust part's (rust/kid-formula). Its questions take paths as two
//  lists of numbers and answer with the same (rust/include/kid/kid_curve.h says how they are laid out); this header turns
//  KIDMCPCurveMath's own types into those lists and an answer back into them - for KIDMCPCurveMath.cpp and the files
//  beside it that hand their questions on (KIDMCPTurn, KIDMCPSolid, KIDMCPPlace, KIDMCPGrow, KIDMCPPicture).
//
//  A FUNCTION OF THE CALLER'S (a curve, a field, a rule) is called back by the Rust part, and NOTHING MAY BE THROWN THROUGH
//   IT: `Called` keeps the function and what it threw; the function a file hands to the Rust part catches everything,
//   keeps it there and answers "no point"; and Rethrow throws it on when the question has come back.
//
//  NOTHING OF THE SDK, and all of it inline: the offline test (a test program) includes it as it is.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPRustPaths_h__
#define __KIDMCPRustPaths_h__

#include "KIDMCPCurveMath.h"
#include "KIDMCPRust.h"
#include "kid/kid_curve.h"

#include <exception>
#include <string>
#include <vector>

namespace KIDMCPRust
{
	/** Paths, or lines of straight pieces, as the two lists the Rust part takes. */
	class PathLists
	{
	public:
		explicit PathLists(const KIDMCPCurveMath::Paths& paths)
		{
			fInts.push_back(static_cast<int64_t>(paths.size()));
			for (size_t i = 0; i < paths.size(); ++i)
				Add(paths[i]);
		}
		explicit PathLists(const KIDMCPCurveMath::Path& path)
		{
			fInts.push_back(1);
			Add(path);
		}
		explicit PathLists(const KIDMCPCurveMath::Polylines& lines)
		{
			fInts.push_back(static_cast<int64_t>(lines.size()));
			for (size_t i = 0; i < lines.size(); ++i)
			{
				fInts.push_back(lines[i].closed ? 1 : 0);
				fInts.push_back(static_cast<int64_t>(lines[i].points.size()));
				for (size_t k = 0; k < lines[i].points.size(); ++k)
				{
					fReals.push_back(lines[i].points[k].x);
					fReals.push_back(lines[i].points[k].y);
				}
			}
		}

		const KidPaths* Get()
		{
			fGiven.ints = fInts.empty() ? nullptr : &fInts[0];
			fGiven.int_count = fInts.size();
			fGiven.reals = fReals.empty() ? nullptr : &fReals[0];
			fGiven.real_count = fReals.size();
			return &fGiven;
		}

	private:
		PathLists(const PathLists&);
		PathLists& operator=(const PathLists&);

		void Add(const KIDMCPCurveMath::Path& path)
		{
			fInts.push_back(path.closed ? 1 : 0);
			fInts.push_back(static_cast<int64_t>(path.knots.size()));
			for (size_t k = 0; k < path.knots.size(); ++k)
			{
				const KIDMCPCurveMath::Knot& knot = path.knots[k];
				fInts.push_back(knot.kind);
				const double six[6] = { knot.in.x, knot.in.y, knot.at.x, knot.at.y, knot.out.x, knot.out.y };
				fReals.insert(fReals.end(), six, six + 6);
			}
		}

		std::vector<int64_t>	fInts;
		std::vector<double>		fReals;
		KidPaths				fGiven;
	};

	/** The next two numbers of an answer as a point (one after the other: the order is the answer's). */
	inline KIDMCPCurveMath::Pt NextPt(Answer& answer)
	{
		KIDMCPCurveMath::Pt point;
		point.x = answer.NextReal();
		point.y = answer.NextReal();
		return point;
	}

	/** The paths an answer holds from where it has been read to, ADDED to `out`. Lists that end before the paths they
		announce do give the paths that are whole. */
	inline void TakePaths(Answer& answer, KIDMCPCurveMath::Paths& out)
	{
		const long long count = answer.NextInt();
		for (long long i = 0; i < count && answer.IntsLeft() >= 2; ++i)
		{
			KIDMCPCurveMath::Path path;
			path.closed = answer.NextFlag();
			const long long knots = answer.NextInt();
			if (knots < 0 || static_cast<unsigned long long>(knots) > answer.IntsLeft() || static_cast<unsigned long long>(knots) > answer.RealsLeft() / 6)
				return;
			path.knots.resize(static_cast<size_t>(knots));
			for (size_t k = 0; k < path.knots.size(); ++k)
			{
				KIDMCPCurveMath::Knot& knot = path.knots[k];
				knot.kind = answer.NextInt32();
				knot.in = NextPt(answer);
				knot.at = NextPt(answer);
				knot.out = NextPt(answer);
			}
			out.push_back(path);
		}
	}

	/** The same for lines of straight pieces. */
	inline void TakeLines(Answer& answer, KIDMCPCurveMath::Polylines& out)
	{
		const long long count = answer.NextInt();
		for (long long i = 0; i < count && answer.IntsLeft() >= 2; ++i)
		{
			KIDMCPCurveMath::Polyline line;
			line.closed = answer.NextFlag();
			const long long points = answer.NextInt();
			if (points < 0 || static_cast<unsigned long long>(points) > answer.RealsLeft() / 2)
				return;
			line.points.resize(static_cast<size_t>(points));
			for (size_t k = 0; k < line.points.size(); ++k)
				line.points[k] = NextPt(answer);
			out.push_back(line);
		}
	}

	/** What most questions come to: the paths made ADDED to `out`, and `why` when it is a "no". */
	inline bool PathsAnswered(KidAnswer* given, KIDMCPCurveMath::Paths& out, std::string& why)
	{
		Answer answer(given);
		TakePaths(answer, out);
		if (answer.Ok())
			return true;
		why = answer.Why();
		return false;
	}

	/** The caller's function while the Rust part calls it back, and what it threw. */
	template <class Function>
	struct Called
	{
		explicit Called(const Function& f) : function(f) {}

		/** After the question has come back: what the function threw is thrown on to the caller. */
		void Rethrow() const
		{
			if (thrown)
				std::rethrow_exception(thrown);
		}

		const Function&		function;
		std::exception_ptr	thrown;

	private:
		Called(const Called&);
		Called& operator=(const Called&);
	};
}

#endif // __KIDMCPRustPaths_h__

// End, KIDMCPRustPaths.h.
