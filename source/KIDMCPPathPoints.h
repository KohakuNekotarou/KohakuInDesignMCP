//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPPathPoints.h - the path points the Direct Selection tool selects, read and selected by script (2026-11-08):
//    app.kesSelectedPathPoints - the PathPoints whose anchors are selected in the front layout, in the selection's order;
//        written, those anchors become the selection ([] - no point stays selected).
//    pathPoint.kesSelected - whether this point's anchor is selected; written true or false, it is added to or taken from the
//        selection.
//  A script gets the polygon from app.selection and never its points (Illustrator has selectedPathPoints; a 2023 thread on the
//  InDesign forum ended "selection stops at the page item"). InDesign keeps them in the layout's path selection - the suite
//  IPathSelectionSuite on the selection manager (layout/IPathSelectionSuite.h: "Based on IPathSelection ... lives on the selection
//  manager boss"), whose IID is the layout UI's: the UI half reads and selects (IKIDMCPUiReader::PathPointSelection /
//  SelectPathPoints - the model half must not drive the UI), this half turns its (item, path, point) into the DOM's PathPoint
//  objects (IPathPointScriptUtils::QueryNthPath / QueryNthPoint - the DOM's own proxies) and back (GetPathIndex / GetPointIndex /
//  QueryParentForInterface).
//  ANCHORS ONLY: a segment selected by itself (clicking on a curve) is the selection's too, as a segment selector - it names no
//   point, and is left out.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPPathPoints_h__
#define __KIDMCPPathPoints_h__

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPPathPoints
{
	/** app.kesSelectedPathPoints, read or written. */
	ErrorCode AccessSelectedPoints(IScriptRequestData* data, IScript* script, std::string& why);

	/** pathPoint.kesSelected, read or written. */
	ErrorCode AccessPointSelected(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPPathPoints_h__

// End, KIDMCPPathPoints.h.
