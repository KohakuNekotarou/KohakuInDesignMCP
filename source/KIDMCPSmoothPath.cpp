//========================================================================================
//
//  KIDMCPSmoothPath.cpp - see KIDMCPSmoothPath.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ICommandSequence.h"			// IAbortableCmdSeq
#include "ICommand.h"
#include "ICurveFitCmdData.h"
#include "IPathGeometry.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "CmdUtils.h"
#include "ErrorUtils.h"
#include "PathTypes.h"
#include "PersistUtils.h"				// ::GetUIDRef
#include "PMPathPoint.h"
#include "PMPoint.h"
#include "ScriptData.h"
#include "SplineID.h"
#include "UIDList.h"

#include "KIDMCPItemSize.h"				// WhyLocked - a locked item is not changed
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPSmoothPath.h"

#include <cmath>
#include <string>
#include <vector>

namespace
{

const int32 kSamples = 8;		///< How many pieces a curved segment of the path is read as, at least: the fit is given points, not curves.
// NO STRETCH OF THE LINE GIVEN TO THE FIT IS LONGER THAN THIS (points): a path of few points and long sides - a rectangle, a
//  text frame - given by its corners alone came back collapsed (measured 2026-11-10: 100 x 60 became three points in 88 x 53;
//  the noise filter averages neighbours, and four points are all neighbours). A line drawn by hand has its points closer than
//  this already and is given as it is.
const double kLongestPiece = 10.0;
// AND THE LINE HAS NO MORE POINTS THAN THIS: the fit's time grows much faster than its points, and nothing stops it - measured
//  2026-12-13, a zigzag with sides of 700 pt: 600 points (42,000 given to the fit) 0.6 s, 3,000 points (210,000) 30 s.
const size_t kMostFitted = 100000;

/** An optional number of the request: `value` is left as it was when the argument is not given. False when it is no number. */
bool ReadNumber(IScriptRequestData* data, const ScriptID& id, double& value)
{
	ScriptData given;
	if (data->ExtractRequestData(id, given) != kSuccess || given.IsEmpty())
		return true;
	PMReal real;
	if (given.GetPMReal(&real) != kSuccess)
		return false;
	value = ::ToDouble(real);
	return true;
}

/** The point at t of the curve from a (leaving by its right handle) to b (arriving by its left). */
PMPoint OnCurve(const PMPathPoint& a, const PMPathPoint& b, double t)
{
	const double u = 1.0 - t;
	const double w0 = u * u * u, w1 = 3.0 * u * u * t, w2 = 3.0 * u * t * t, w3 = t * t * t;
	const PMPoint p0 = a.GetAnchorPoint(), p1 = a.GetRightDirPoint(), p2 = b.GetLeftDirPoint(), p3 = b.GetAnchorPoint();
	return PMPoint(w0 * ::ToDouble(p0.X()) + w1 * ::ToDouble(p1.X()) + w2 * ::ToDouble(p2.X()) + w3 * ::ToDouble(p3.X()),
				   w0 * ::ToDouble(p0.Y()) + w1 * ::ToDouble(p1.Y()) + w2 * ::ToDouble(p2.Y()) + w3 * ::ToDouble(p3.Y()));
}

double Distance(const PMPoint& a, const PMPoint& b)
{
	const double dx = ::ToDouble(a.X()) - ::ToDouble(b.X()), dy = ::ToDouble(a.Y()) - ::ToDouble(b.Y());
	return std::sqrt(dx * dx + dy * dy);
}

bool Same(const PMPoint& a, const PMPoint& b)
{
	return std::fabs(::ToDouble(a.X()) - ::ToDouble(b.X())) < 0.01 && std::fabs(::ToDouble(a.Y()) - ::ToDouble(b.Y())) < 0.01;
}

}	// namespace


/* Smooth
*/
ErrorCode KIDMCPSmoothPath::Smooth(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	InterfacePtr<IPathGeometry> path(item, UseDefaultIID());
	if (item.GetDataBase() == nil || path == nil || path->GetNumPaths() < 1)
	{
		why = "this item has no path";
		return kInvalidParameterError;
	}
	if (path->GetNumPaths() != 1)
	{
		why = "this item has " + std::to_string(path->GetNumPaths()) + " paths (a compound path): one path at a time - release the compound path first";
		return kInvalidParameterError;
	}
	const int32 points = path->GetNumPoints(0);
	if (points < 3)
	{
		why = "a path of fewer than three points has nothing to smooth";
		return kInvalidParameterError;
	}
	const bool closed = path->IsPathClosed(0) != kFalse;
	// ASKED HERE: kCurveFitCmdBoss fits a locked item's path without a word (measured 2026-11-10).
	const std::string locked = KIDMCPItemSize::WhyLocked(item);
	if (!locked.empty())
	{
		why = "this item's path is not changed: " + locked;
		return kInvalidParameterError;
	}

	// The four numbers, as ICurveFitCmdData.h describes them; left out, what its author used for a line drawn by hand.
	double fidelity = 2.5, corner = 180.0, smoothing = 50.0, noise = 4.0;
	if (!ReadNumber(data, p_KIDMCPSmoothFidelity, fidelity) || !(fidelity > 0.0 && fidelity <= 1000.0))		// "inside": NaN is refused too
	{
		why = "fidelity is a distance in points, above 0 (2.5 when left out): the smaller, the closer the curve keeps to the points";
		return kInvalidParameterError;
	}
	if (!ReadNumber(data, p_KIDMCPSmoothCorners, corner) || !(corner >= 0.0 && corner <= 180.0))
	{
		why = "corner angle is 0 to 180 degrees (180 when left out: every sharp turn stays a corner; 0: none does)";
		return kInvalidParameterError;
	}
	if (!ReadNumber(data, p_KIDMCPSmoothSmoothing, smoothing) || !(smoothing >= 0.0 && smoothing <= 200.0))
	{
		why = "smoothing is 0 to 200 (50 when left out; 0 turns it off)";
		return kInvalidParameterError;
	}
	if (!ReadNumber(data, p_KIDMCPSmoothNoise, noise) || !(noise >= 0.0 && noise <= 12.0))
	{
		why = "noise level is 0 to 12 passes of the noise filter (4 when left out; 0 turns it off)";
		return kInvalidParameterError;
	}

	// The line to fit: the path's points, each segment read as pieces no longer than kLongestPiece - a curved one as kSamples
	// pieces at least. A closed path's first point once more at the end, so the fitted line comes back to where it began.
	std::vector<PMPoint> line;
	const int32 segments = closed ? points : points - 1;
	for (int32 n = 0; n < points; ++n)
	{
		const PMPathPoint a = path->GetNthPoint(0, n);
		line.push_back(a.GetAnchorPoint());
		if (n < segments)
		{
			const PMPathPoint b = path->GetNthPoint(0, (n + 1) % points);
			const bool curved = !Same(a.GetRightDirPoint(), a.GetAnchorPoint()) || !Same(b.GetLeftDirPoint(), b.GetAnchorPoint());
			// (a curve is no longer than its three control sides together)
			const double length = Distance(a.GetAnchorPoint(), a.GetRightDirPoint()) + Distance(a.GetRightDirPoint(), b.GetLeftDirPoint())
								  + Distance(b.GetLeftDirPoint(), b.GetAnchorPoint());
			int32 pieces = static_cast<int32>(std::ceil(length / kLongestPiece));
			if (curved && pieces < kSamples)
				pieces = kSamples;
			if (pieces > 2000)
				pieces = 2000;
			for (int32 k = 1; k < pieces; ++k)
			{
				const double t = static_cast<double>(k) / pieces;
				if (curved)
					line.push_back(OnCurve(a, b, t));
				else		// evenly along a straight side (a curve's own parameter would crowd the points at its ends)
					line.push_back(PMPoint(::ToDouble(a.GetAnchorPoint().X()) * (1.0 - t) + ::ToDouble(b.GetAnchorPoint().X()) * t,
										   ::ToDouble(a.GetAnchorPoint().Y()) * (1.0 - t) + ::ToDouble(b.GetAnchorPoint().Y()) * t));
			}
		}
	}
	if (closed)
		line.push_back(line[0]);
	if (line.size() > kMostFitted)
	{
		why = "this path is too long to smooth at once - read every " + std::to_string(static_cast<int>(kLongestPiece)) + " pt it is "
			  + std::to_string(line.size()) + " points, and the most is " + std::to_string(kMostFitted) + ": cut it into shorter paths first";
		return kInvalidParameterError;
	}

	// NOTHING IS BEGUN UNDER A SET GLOBAL ERROR - a command processed under one ends in a protective shutdown (CmdUtils.h).
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
	{
		why = "InDesign has an error pending from something before this, so no command is run";
		return kFailure;
	}
	IAbortableCmdSeq* const sequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPSmoothPath");
	if (sequence == nil)
	{
		why = "InDesign's command sequence could not be begun";
		return kFailure;
	}
	PMString name("Smooth Path");
	name.SetTranslatable(kFalse);
	sequence->SetName(name);

	InterfacePtr<ICommand> cmd(CmdUtils::CreateCommand(kCurveFitCmdBoss));
	InterfacePtr<IPathGeometry> input(cmd, UseDefaultIID());
	InterfacePtr<ICurveFitCmdData> fit(cmd, IID_ICURVEFITCMDDATA);
	if (cmd == nil || input == nil || fit == nil)
	{
		CmdUtils::AbortCommandSequence(sequence);
		why = "InDesign's curve fitting command could not be made";
		return kFailure;
	}
	// THE FIRST POINT TWICE: the fitted line begins at the input's SECOND point (KIDMCPSmoothPath.h).
	const int32 into = input->AddNewPath(static_cast<int32>(line.size()) + 1);
	input->AddPoint(into, PMPathPoint(line[0]));
	for (size_t i = 0; i < line.size(); ++i)
		input->AddPoint(into, PMPathPoint(line[i]));
	fit->Set(item, PMReal(fidelity), PMReal(corner), PMReal(smoothing), static_cast<int16>(noise));
	ErrorCode result = CmdUtils::ProcessCommand(cmd);
	if (result != kSuccess)
	{
		CmdUtils::AbortCommandSequence(sequence);
		why = "InDesign did not fit the curve (its error " + std::to_string(static_cast<int>(result)) + ": " + ErrorUtils::PMGetErrorString(result).GetUTF8String()
			  + ") - is the item locked?";
		return result;
	}

	// WHAT CAME BACK IS COUNTED: a path of no length - its points all on one spot - came back with no path at all, and the item
	//  was left so (measured 2026-12-13). Fewer points than a path has: everything taken back.
	InterfacePtr<IPathGeometry> fitted(item, UseDefaultIID());
	const int32 now = (fitted != nil && fitted->GetNumPaths() == 1) ? fitted->GetNumPoints(0) : 0;
	if (now < (closed ? 3 : 2))
	{
		CmdUtils::AbortCommandSequence(sequence);
		why = "the fit left no path (it came back with " + std::to_string(now) + " points) - a path of no length has nothing to smooth; left as it was";
		return kFailure;
	}

	// A closed path came back open, its last point on its first: that point folded into the first (its incoming handle kept),
	// and the path closed again.
	if (closed)
	{
		InterfacePtr<ICommand> set(CmdUtils::CreateCommand(kSetSplineFramePointsCmdBoss));
		InterfacePtr<IPathGeometry> setPaths(set, IID_IPATHGEOMETRY);
		if (set == nil || setPaths == nil)
		{
			CmdUtils::AbortCommandSequence(sequence);
			why = "InDesign's command that sets a path could not be made";
			return kFailure;
		}
		const PMPathPoint first = fitted->GetNthPoint(0, 0), last = fitted->GetNthPoint(0, now - 1);
		const bool folded = Same(first.GetAnchorPoint(), last.GetAnchorPoint());
		const int32 closedPath = setPaths->AddNewPath(now);
		if (folded)
			setPaths->AddPoint(closedPath, PMPathPoint(kCK, last.GetLeftDirPoint(), first.GetAnchorPoint(), first.GetRightDirPoint()));
		else
			setPaths->AddPoint(closedPath, first);
		for (int32 n = 1; n < (folded ? now - 1 : now); ++n)
			setPaths->AddPoint(closedPath, fitted->GetNthPoint(0, n));
		setPaths->ClosePath(closedPath);
		set->SetItemList(UIDList(item));
		result = CmdUtils::ProcessCommand(set);
		if (result != kSuccess)
		{
			CmdUtils::AbortCommandSequence(sequence);
			why = "InDesign did not close the fitted path again (its error " + std::to_string(static_cast<int>(result)) + ")";
			return result;
		}
	}
	CmdUtils::EndCommandSequence(sequence);

	ScriptData count;
	count.SetInt32(fitted->GetNumPaths() > 0 ? fitted->GetNumPoints(0) : 0);
	data->AppendReturnData(script, methodID, count);
	return kSuccess;
}

// End, KIDMCPSmoothPath.cpp.
