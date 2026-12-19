//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a colour by its values, made once: see KIDMCPColours.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IColorData.h"
#include "IGraphicStateUtils.h"			// CreateTemporaryRenderObject - a colour not yet in the document
#include "IInkData.h"
#include "IRenderingObject.h"
#include "ISwatchList.h"				// FindSwatch - a colour the document has already
#include "ISwatchUtils.h"				// CreateNewSwatch
#include "ColorSystemID.h"				// kPMColorBoss
#include "Utils.h"

#include "KIDMCPColours.h"

UID KIDMCPColours::Unnamed(IDataBase* db, int32 space, const ColorArray& parts)
{
	Utils<ISwatchUtils> swatches;
	Utils<IGraphicStateUtils> states;
	if (!swatches || !states)
		return kInvalidUID;
	InterfacePtr<ISwatchList> list(swatches->QuerySwatchList(db));
	if (list != nil)
	{
		const UIDRef found = list->FindSwatch(space, parts);
		if (found.GetUID() != kInvalidUID)
			return found.GetUID();
	}
	InterfacePtr<IRenderingObject> render(states->CreateTemporaryRenderObject(kPMColorBoss));
	InterfacePtr<IColorData> colour(render, UseDefaultIID());
	InterfacePtr<IInkData> ink(render, UseDefaultIID());
	if (render == nil || colour == nil)
		return kInvalidUID;
	colour->SetColorData(space, parts);
	render->SetVisibility(kFalse);		// unnamed: not among the Swatches panel's
	render->SetCanDelete(kTrue);
	if (ink != nil)
		ink->SetInkType(IInkData::kProcessInk);
	return swatches->CreateNewSwatch(kPMColorBoss, render, db, kFalse);
}

// End, KIDMCPColours.cpp.
