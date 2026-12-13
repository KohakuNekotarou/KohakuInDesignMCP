//========================================================================================
//
//  KIDMCPDom.h
//
//  What this InDesign's scripting DOM actually contains - asked of InDesign itself, not
//  remembered from a manual. A Python script's help() reads it (KIDMCPDomRequest, "help").
//
//
//  WHERE IT MAY RUN
//
//  Main thread only. This touches the object model, which another thread may not (Programming
//  Guide vol 1, "Multithreading", Rule 3).
//
//========================================================================================

#ifndef __KIDMCPDom_h__
#define __KIDMCPDom_h__

#include "RequestContext.h"		// ScriptInfo::RequestContext - by value in the signature below

#include <string>

/** Scripting DOM reporting. Free functions: there is one DOM per context, and nothing to own.
*/
namespace KIDMCPDom
{
	/** Answers one question about the DOM - a call of the tool dom, a Python script's help().

		object alone lists an object; find alone searches the whole DOM; both together list the
		members of one object that match find (since 2026-09-02). The caller rejects a call that
		supplies neither - a default here would answer a question nobody asked.

		@param context IN the ExtendScript context the caller runs under. Whose DOM is read: an
		       element published with kNotSupported for one client is not there for another.
		@param object IN the name of a scripting object ("Story", "Document"). Reports what can
		       be called ON it, INCLUDING what it inherits, because that is what a caller can
		       actually write.
		@param find IN a fragment of a name, matched without regard to case across objects,
		       properties, methods and enumerations. Reports where each hit is DECLARED, without
		       inheritance - the same name inherited by ninety subclasses is ninety rows that say
		       one thing.
		@param client IN whose DOM to read instead: empty or "extendscript" for context itself;
		       "idml" / "idml-import" for what an IDML file is written from / read into; "inx" /
		       "inx-import" for traditional INX. Anything else is refused with the list.
		@param out OUT the report, or the reason there is none.
		@return kTrue when there is an answer. kFalse marks the result as an error, which is
		        what "no object by that name" is: it ran, and the caller needs to try something
		        else.
	*/
	bool Describe(const ScriptInfo::RequestContext& context,
				  const std::string& object,
				  const std::string& find,
				  const std::string& client,
				  std::string& out);
}

#endif // __KIDMCPDom_h__
