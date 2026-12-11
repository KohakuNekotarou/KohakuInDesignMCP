//========================================================================================
//
//  KIDMCPTransparency.cpp - spread / page / pageItem .kesUsesTransparency: see KIDMCPTransparency.h for what is asked and why.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IDocument.h"
#include "IGeometry.h"
#include "IHierarchy.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IShape.h"
#include "ISpread.h"
#include "IXPManager.h"
#include "MasterPageID.h"				// kMasterPagesBoss - a master spread
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"
#include "SpreadID.h"					// kSpreadBoss, kPageBoss
#include "TransformUtils.h"				// InnerToPasteboardMatrix / TransformInnerRectToPasteboard
#include "Utils.h"

#include "KIDMCPScriptingDefs.h"
#include "KIDMCPTransparency.h"

#include <algorithm>

namespace
{
	/** Iterating as printing does: hidden and non-printing layers skipped, items as they print. */
	const int32 kAsPrinted = IShape::kSkipHiddenLayers | IShape::kSkipNonPrintingLayers | IShape::kIteratePrinting;

	/** A page's bounds in its spread's coordinates - the rectangle SpreadContainsTransparency searches within. */
	PMRect PageInSpread(IGeometry* page, IGeometry* spread)
	{
		PMRect box = page->GetStrokeBoundingBox();
		::TransformInnerRectToPasteboard(page, &box);
		const PMMatrix toSpread = ::InnerToPasteboardMatrix(spread).Inverse();
		PMPoint corners[2] = { PMPoint(box.Left(), box.Top()), PMPoint(box.Right(), box.Bottom()) };
		toSpread.Transform(&corners[0]);
		toSpread.Transform(&corners[1]);
		return PMRect(std::min(corners[0].X(), corners[1].X()), std::min(corners[0].Y(), corners[1].Y()),
					  std::max(corners[0].X(), corners[1].X()), std::max(corners[0].Y(), corners[1].Y()));
	}
}	// anonymous namespace


ErrorCode KIDMCPTransparency::Get(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef ref = ::GetUIDRef(script);
	IDataBase* const db = ref.GetDataBase();
	if (db == nil)
	{
		why = "kesUsesTransparency is read of a spread, a page or a page item";
		return kInvalidParameterError;
	}
	InterfacePtr<IDocument> doc(db, db->GetRootUID(), UseDefaultIID());
	InterfacePtr<IXPManager> xp(doc != nil ? doc->GetDocWorkSpace() : UIDRef(nil, kInvalidUID), UseDefaultIID());
	if (xp == nil)
	{
		why = "this document's transparency manager could not be had";
		return kFailure;
	}
	const ClassID cls = db->GetClass(ref.GetUID());
	bool uses = false;
	if (cls == kSpreadBoss || cls == kMasterPagesBoss)
	{
		// A spread: anything on it that prints - its pasteboard too, so the rectangle searched is wider than any pasteboard (a spread's
		// own bounds were not measured to hold it) - its masters' items included.
		const PMRect everywhere(-100000, -100000, 100000, 100000);
		uses = xp->SpreadContainsTransparency(ref.GetUID(), everywhere, kAsPrinted) != 0;
	}
	else if (cls == kPageBoss)
	{
		// A page: what prints within its bounds, its master's items included ("whether a given page has transparency").
		InterfacePtr<IHierarchy> hierarchy(ref, UseDefaultIID());
		const UID spreadUID = (hierarchy != nil) ? hierarchy->GetSpreadUID() : kInvalidUID;
		InterfacePtr<IGeometry> page(ref, UseDefaultIID());
		InterfacePtr<IGeometry> spread(db, spreadUID, UseDefaultIID());
		if (page == nil || spread == nil)
		{
			why = "this page's spread could not be had";
			return kFailure;
		}
		uses = xp->SpreadContainsTransparency(spreadUID, PageInSpread(page, spread), kAsPrinted) != 0;
	}
	else
	{
		// A page item: the item itself.
		InterfacePtr<IShape> shape(ref, UseDefaultIID());
		if (shape == nil)
		{
			why = "kesUsesTransparency is read of a spread, a page or a page item";
			return kInvalidParameterError;
		}
		uses = xp->ItemHasTransparency(shape) != 0;
	}
	ScriptData out;
	out.SetBoolean(uses ? kTrue : kFalse);
	data->AppendReturnData(script, ScriptID(p_KIDMCPUsesTransparency), out);
	return kSuccess;
}

// End, KIDMCPTransparency.cpp.
