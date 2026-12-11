//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - story.kesVertical (2026-11-12): whether a story is set vertically - lines from top to
//  bottom, one after another from the right of the frame to the left - read and written.
//
//  WHY: a story's orientation is InDesign's own (IStoryOptions, on every story), and a Japanese InDesign's scripting DOM names
//   it (story.storyPreferences.storyOrientation). The scripting DOM of other language versions is reported to have no such
//   property (forum reports, not Adobe's word; this plug-in was made on a Japanese InDesign and that could not be measured),
//   though a document with vertical stories opens and shows in them, and an IDML whose StoryOrientation was edited by hand is
//   read as vertical. This property is on a Story in every language version, and writes THE ROAD AN IDML TAKES: InDesign's
//   own IDML import DOM (KIDMCPIdmlValue::Write - its setter runs InDesign's own command, one undo step).
//  NOTHING OF THIS PLUG-IN IS KEPT: the value is the story's own. A document made vertical this way opens anywhere, with
//   this plug-in or without.
//  ONLY THE ORIENTATION: how the letters stand in the lines is the paragraph's composer's and the characters' attributes'
//   (a Japanese composer sets kana and kanji upright, and Roman letters on their side unless rotateSingleByteCharacters).
//
//========================================================================================

#ifndef __KIDMCPStoryVertical_h__
#define __KIDMCPStoryVertical_h__

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPStoryVertical
{
	/** story.kesVertical: the value into data's return data, or - a put - the story set so. As it is already: nothing is
		done, and no undo step made. What cannot be done is said in `why`. */
	ErrorCode Access(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPStoryVertical_h__

// End, KIDMCPStoryVertical.h.
