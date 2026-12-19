//========================================================================================
//
//  Kohaku MCP for Adobe InDesign (UI half): keeps the linker from dropping implementations nothing appears
//  to call.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "InterfaceFactory.h"

extern bool16 gFalse;

/** References all implementations to stop the compiler dead stripping them from the executable image.
*/
void DontDeadStrip();

void DontDeadStrip()
{
	if (gFalse)
	{
#include "KIDMCPUIFactoryList.h"
	}
}
