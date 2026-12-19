//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a flat shape turned in space: see KIDMCPTurn.h.
//
//  THE ARITHMETIC IS THE RUST PART'S (rust/kid-formula, its turn; 2026-11-24): this file hands every question on through
//   rust/include/kid/kid_draw.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPTurn.h"

#include "KIDMCPRustPaths.h"
#include "kid/kid_draw.h"

namespace
{

/** A pose as the six numbers the Rust part takes. */
struct Six
{
	double	numbers[6];
	explicit Six(const KIDMCPTurn::Pose& pose)
	{
		numbers[0] = pose.spin;
		numbers[1] = pose.tip;
		numbers[2] = pose.roll;
		numbers[3] = pose.scale;
		numbers[4] = pose.depth;
		numbers[5] = pose.distance;
	}
};

}	// anonymous namespace

namespace KIDMCPTurn
{

bool Turn(const KIDMCPCurveMath::Paths& flat, double middleX, double middleY, const Pose& pose, double tolerance, size_t mostKnots,
		  KIDMCPCurveMath::Paths& out, std::string& why)
{
	KIDMCPRust::PathLists given(flat);
	const Six six(pose);
	return KIDMCPRust::PathsAnswered(::kid_turn(given.Get(), middleX, middleY, six.numbers, tolerance, mostKnots), out, why);
}

bool See(const Pose& pose, double middleX, double middleY, double x, double y, double depth, KIDMCPCurveMath::Pt& seen, double* toEye)
{
	const Six six(pose);
	return ::kid_turn_see(six.numbers, middleX, middleY, x, y, depth, &seen.x, &seen.y, toEye) != 0;
}

void Point(const Pose& pose, double x, double y, double z, double& outX, double& outY, double& outZ)
{
	const Six six(pose);
	double three[3] = { outX, outY, outZ };
	::kid_turn_point(six.numbers, x, y, z, three);
	outX = three[0];
	outY = three[1];
	outZ = three[2];
}

}	// namespace KIDMCPTurn

// End, KIDMCPTurn.cpp.
