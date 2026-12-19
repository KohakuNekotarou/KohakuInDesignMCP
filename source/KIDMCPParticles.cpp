//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - things that fall: see KIDMCPParticles.h.
//
//  WHERE THE THINGS FALL IS WORKED OUT BY THE RUST PART (rust/kid-formula, its particles; 2026-11-24): this file hands the
//   question on through rust/include/kid/kid_draw.h - a thing as six numbers, the room as four.
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPParticles.h"

#include "KIDMCPRust.h"
#include "kid/kid_draw.h"

namespace KIDMCPParticles
{

bool At(const std::vector<Body>& bodies, const std::string& rules, const Room& room, double time, std::vector<Pose>& out, std::string& why)
{
	out.clear();
	// A thing: x, y, w, h, 1 when it has a floor of its own, that floor's height.
	std::vector<double> things;
	things.reserve(bodies.size() * 6);
	for (size_t k = 0; k < bodies.size(); ++k)
	{
		const double six[6] = { bodies[k].x, bodies[k].y, bodies[k].w, bodies[k].h, bodies[k].hasGround ? 1.0 : 0.0, bodies[k].ground };
		things.insert(things.end(), six, six + 6);
	}
	const double four[4] = { room.floor, room.left, room.right, room.keepX ? 1.0 : 0.0 };
	typedef const double (*Sixes)[6];
	KIDMCPRust::Answer answer(::kid_particles_at(things.empty() ? nullptr : reinterpret_cast<Sixes>(&things[0]), bodies.size(), KIDMCPRust::Bytes(rules),
												 rules.size(), four, time));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	out.reserve(answer.Reals() / 3);
	while (answer.RealsLeft() >= 3)
	{
		Pose pose;
		pose.x = answer.NextReal();
		pose.y = answer.NextReal();
		pose.angle = answer.NextReal();
		out.push_back(pose);
	}
	return true;
}

}	// namespace KIDMCPParticles

// End, KIDMCPParticles.cpp.
