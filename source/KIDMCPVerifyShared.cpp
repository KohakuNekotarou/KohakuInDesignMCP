//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the part of KIDMCPVerify both editions build: a page's name as a person reads it.
//  The scripting DOM's index names the page of a note with it (KIDMCPIndexNotes). See KIDMCPVerify.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IDocument.h"
#include "IHierarchy.h"			// GetSpreadUID - a master page is told by its spread
#include "IMasterSpread.h"
#include "IPageList.h"			// page labels a person can act on - sections mean these are not 1..n
#include "PMString.h"

#include "KIDMCPVerify.h"


namespace
{

/** A PMString as UTF-8, untranslated. */
std::string Utf8(PMString s)
{
	s.SetTranslatable(kFalse);
	return s.GetUTF8String();
}

}	// anonymous namespace


/** A page as a person reads it - "p.iv" (its label: sections exist) or "master A-Master" - and its ordinal, 1-based in
	the document, or 0 for a master page. The master is told by its spread (IMasterSpread), not by GetPageIndex, whose
	header does not say what it answers for a page the document's page list does not hold. */
std::string KIDMCPVerify::PageWords(IDocument* doc, IDataBase* db, UID page, int32& ordinal)
{
	ordinal = 0;
	{
		InterfacePtr<IHierarchy> pageHier(db, page, UseDefaultIID());
		InterfacePtr<IMasterSpread> master(db, (pageHier != nil) ? pageHier->GetSpreadUID() : kInvalidUID, UseDefaultIID());
		if (master != nil)
		{
			PMString name;
			master->GetName(&name);
			return "master " + Utf8(name);
		}
	}
	InterfacePtr<IPageList> pages(doc, UseDefaultIID());
	const int32 index = (pages != nil) ? pages->GetPageIndex(page) : -1;
	if (index < 0)
		return std::string();
	ordinal = index + 1;
	PMString label;
	pages->GetPageString(page, &label, kFalse, kFalse);
	return "p." + Utf8(label);
}


std::string KIDMCPVerify::PageName(IDataBase* db, uint32 page)
{
	if (db == nil || page == 0)
		return std::string();
	InterfacePtr<IDocument> doc(db, db->GetRootUID(), UseDefaultIID());
	int32 ordinal = 0;
	return (doc != nil) ? KIDMCPVerify::PageWords(doc, db, UID(page), ordinal) : std::string();
}
