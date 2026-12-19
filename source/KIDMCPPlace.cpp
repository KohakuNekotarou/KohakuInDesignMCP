//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - putting an item somewhere, turned (KIDMCPPlace.h says what and why).
//
//  THE ARITHMETIC IS THE RUST PART'S (rust/kid-formula, its place; 2026-11-24): this file hands every question on
//   through rust/include/kid/kid_draw.h.
//   ONE THING IS READ DIFFERENTLY SINCE: a label's numbers (Unpack) are a sign, digits with or without a point, and an
//   exponent - nothing else. The C++ before left them to the C++ library's stream, which also read a number written in
//   sixteens (0x1p3); Pack never writes one.
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPPlace.h"

#include "KIDMCPRustPaths.h"
#include "kid/kid_draw.h"

namespace
{

/** A matrix as the six numbers the Rust part takes. */
struct Six
{
	double	numbers[6];
	explicit Six(const KIDMCPPlace::Matrix& m)
	{
		numbers[0] = m.a;
		numbers[1] = m.b;
		numbers[2] = m.c;
		numbers[3] = m.d;
		numbers[4] = m.tx;
		numbers[5] = m.ty;
	}
};

}	// anonymous namespace

KIDMCPPlace::Matrix KIDMCPPlace::Placed(const Matrix& home, double homeX, double homeY, double x, double y, double turn)
{
	const Six six(home);
	double placed[6] = { home.a, home.b, home.c, home.d, home.tx, home.ty };
	::kid_place_placed(six.numbers, homeX, homeY, x, y, turn, placed);
	Matrix out;
	out.a = placed[0];
	out.b = placed[1];
	out.c = placed[2];
	out.d = placed[3];
	out.tx = placed[4];
	out.ty = placed[5];
	return out;
}

double KIDMCPPlace::TurnOf(const Matrix& m)
{
	const Six six(m);
	return ::kid_place_turn_of(six.numbers);
}

std::vector<size_t> KIDMCPPlace::Pieces(const KIDMCPCurveMath::Paths& paths)
{
	KIDMCPRust::PathLists given(paths);
	KIDMCPRust::Answer answer(::kid_place_pieces(given.Get()));
	std::vector<size_t> out;
	out.reserve(answer.Ints());
	while (answer.IntsLeft() > 0)
		out.push_back(static_cast<size_t>(answer.NextInt()));
	// (An answer that is none - a fault of the Rust part - is every path a piece of its own: a caller walks this by path.)
	if (out.size() != paths.size())
	{
		out.resize(paths.size());
		for (size_t i = 0; i < out.size(); ++i)
			out[i] = i;
	}
	return out;
}

bool KIDMCPPlace::MovePiece(KIDMCPCurveMath::Paths& paths, const std::vector<size_t>& pieceOf, size_t piece, const Matrix& innerToPasteboard,
							double homeX, double homeY, double x, double y, double turn)
{
	KIDMCPRust::PathLists given(paths);
	const Six six(innerToPasteboard);
	KIDMCPRust::Answer answer(::kid_place_move_piece(given.Get(), pieceOf.empty() ? nullptr : &pieceOf[0], pieceOf.size(), piece, six.numbers,
													 homeX, homeY, x, y, turn));
	if (!answer.Ok())
		return false;
	KIDMCPCurveMath::Paths moved;
	KIDMCPRust::TakePaths(answer, moved);
	if (moved.size() != paths.size())
		return false;
	paths.swap(moved);
	return true;
}

std::string KIDMCPPlace::Pack(const Matrix& m)
{
	const Six six(m);
	KIDMCPRust::Answer answer(::kid_place_pack(six.numbers));
	return answer.Text(0);
}

bool KIDMCPPlace::Unpack(const std::string& text, Matrix& out)
{
	KIDMCPRust::Answer answer(::kid_place_unpack(KIDMCPRust::Bytes(text), text.size()));
	if (!answer.Ok() || answer.Reals() < 6)
		return false;
	out.a = answer.NextReal();
	out.b = answer.NextReal();
	out.c = answer.NextReal();
	out.d = answer.NextReal();
	out.tx = answer.NextReal();
	out.ty = answer.NextReal();
	return true;
}

// End, KIDMCPPlace.cpp.
