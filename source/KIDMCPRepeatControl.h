//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - Repeat Last Action's model half: the switch's state and the style a person applied, for the
//  rest of the model half. The UI half reaches the same through IKIDMCPRepeatControl.h.
//
//========================================================================================

#ifndef __KIDMCPRepeatControl_h__
#define __KIDMCPRepeatControl_h__

class ICommand;
class IDataBase;

namespace KIDMCPRepeat
{
	/** Whether the person's actions are watched - either Last Action window's switch on (2026-11-17: Show Last Action Window,
		Show Recent Actions Window - read from KIDMCPSettings.json once, then kept here). Cheap: asked at the end of every
		outermost command. Main thread only. */
	bool IsOn();

	/** A document's outermost command just ended (KIDMCPCommandEvents' After Do at depth 0). Records the style it applied when
		it is a person's style application and the switch is on. Reads the command's own data only, never the document.
		Main thread only. */
	void NoteCommandEnded(IDataBase* db, ICommand* cmd);

	/** A document is closing (KIDMCPCommandEvents::Forget): its style is no longer the last one (LastStyle answers none). */
	void ForgetDocument(IDataBase* db);
}

#endif // __KIDMCPRepeatControl_h__
