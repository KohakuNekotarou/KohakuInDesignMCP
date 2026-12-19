//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a flat shape pushed back to a solid: see KIDMCPSolid.h.
//
//  THE ARITHMETIC IS THE RUST PART'S (rust/kid-formula, its solid; 2026-11-24): this file hands every question on
//   through rust/include/kid/kid_draw.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPSolid.h"

#include "KIDMCPRustPaths.h"
#include "kid/kid_draw.h"

namespace KIDMCPSolid
{

bool Solid(const KIDMCPCurveMath::Paths& flat, double middleX, double middleY, const KIDMCPTurn::Pose& pose, double thick,
		   const Light& light, double tolerance, size_t mostParts, std::vector<Part>& out, std::string& why)
{
	KIDMCPRust::PathLists given(flat);
	const double six[6] = { pose.spin, pose.tip, pose.roll, pose.scale, pose.depth, pose.distance };
	const double three[3] = { light.x, light.y, light.z };
	KIDMCPRust::Answer answer(::kid_solid(given.Get(), middleX, middleY, six, thick, three, tolerance, mostParts));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	// The parts: for each, whether it is the face, its shade, how far it stands toward the eye, and its paths.
	const long long count = answer.NextInt();
	for (long long i = 0; i < count && answer.IntsLeft() >= 2 && answer.RealsLeft() >= 2; ++i)
	{
		Part part;
		part.face = answer.NextFlag();
		part.shade = answer.NextReal();
		part.toEye = answer.NextReal();
		KIDMCPRust::TakePaths(answer, part.paths);
		out.push_back(part);
	}
	return true;
}

double Tint(double shade, double dark, double lit)
{
	return ::kid_solid_tint(shade, dark, lit);
}

}	// namespace KIDMCPSolid

// End, KIDMCPSolid.cpp.
