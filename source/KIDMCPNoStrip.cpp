//========================================================================================
//
//  Kohaku MCP for Adobe InDesign (model half): keeps the linker from dropping implementations nothing
//  appears to call. Every implementation is reached through the object model rather than by
//  name, so without this the linker would be right to remove them.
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
#include "KIDMCPFactoryList.h"
	}
}
