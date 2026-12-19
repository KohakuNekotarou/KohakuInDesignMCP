//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - KIDMCPCrossing as the scripts-only edition (KIDMCP_SCRIPTS_ONLY) has it: no door,
//  so no call crosses to the main thread, and what is left is the count of this plug-in's own script-event dispatches.
//  MainThreadDepth counts each DispatchScope (KIDMCPCrossing.h), and a dispatch waits while one stands - kesAfterCommand
//  and kesAfterTextChange do not run inside each other's listeners (KIDMCPCommandEvents' AtTheTop). The MCP edition
//  builds KIDMCPCrossing.cpp instead; there this file is empty.
//
//========================================================================================

#include "VCPlugInHeaders.h"


#include "KIDMCPCrossing.h"


namespace
{

int gDepth = 0;					///< DispatchScopes standing - main thread only
const char* gDispatching = nil;	///< the innermost one's words

}	// anonymous namespace


int KIDMCPCrossing::MainThreadDepth()
{
	return gDepth;
}

KIDMCPCrossing::DispatchScope::DispatchScope(const char* what) : fOuter(gDispatching)
{
	++gDepth;
	gDispatching = what;
}

KIDMCPCrossing::DispatchScope::~DispatchScope()
{
	--gDepth;
	gDispatching = fOuter;
}

