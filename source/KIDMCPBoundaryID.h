//========================================================================================
//
//  Kohaku InDesign MCP: the strings and numbers BOTH halves have to agree on.
//
//  ***** ONE DEFINITION, TWO PLUG-INS. ***** The product's name, its author, its version and
//  the company node its menus hang under are read by KIDMCP (the model half) and by KIDMCPUI (the UI
//  half). Defined twice they drift, and the drift is invisible: two string tables translating
//  the same company key to different values leaves it undefined which one the menu shows.
//  So they live here, and both ID headers include this file.
//
//  KIDMCPUI including a header out of the model half IS the dependency direction: UI -> model,
//  never the other way. Same arrangement as KCM's
//  KCMBoundaryID.h (KESCMBoundaryID.h before KCM's rename).
//
//========================================================================================

#ifndef __KIDMCPBoundaryID_h__
#define __KIDMCPBoundaryID_h__

#include "SDKDef.h"

// Company:
#define kKIDMCPCompanyKey	"KohakuNekotarou"	// Internal key used to build menu paths. This is a string-table KEY, not what a person sees: both tables map it to "Kohaku Plug-Ins", so the group reads Plug-Ins > Kohaku Plug-Ins > ... . KFC/KESCL/KCM/KT (KBS/KESCM before their renames) use the same key, which is what puts every Kohaku plug-in in one group.
#define kKIDMCPCompanyValue	"KohakuNekotarou"	// Company name displayed externally (the Missing Plug-in dialog).

// The product:
#define kKIDMCPProductName	"Kohaku InDesign MCP"	// What a person reads: the About item, the About box, the dialog's title bar. THE one definition. No ":" and no bare "&".
// What the .rc files add to the product name in File Properties > Details: this source builds
// the scripts-only edition (KIDMCP_SCRIPTS_ONLY), and its two .pln files say so without being loaded.
#define kKIDMCPEditionSuffix	" (Scripts only)"
// The ExtendScript engine this plug-in runs every script in.
//
// IT MOVED HERE ON 2026-08-28 BECAUSE THE UI HALF NEEDS IT TOO. Cancelling a running script
//  means finding its IScriptRunner, and that interface lives on the ENGINE's boss
//  (read out of the object-model dump on the UXP engine of the day, not guessed; the script
//  MANAGER does not carry it, which is what the first attempt got wrong and what GET /status
//  reported as "no IScriptRunner on the ... manager"). Engines are found by name, so
//  both halves have to agree on the name, so it belongs in the file they share.
#define kKIDMCPEngineName	"KohakuInDesignMCP"

// kKIDMCPBusyBarTitle(W) AND kKIDMCPBarShowMs STOOD HERE until 2026-10-12 - the busy progress bar's
//  title (a name of its own, so the stuck-detector would not count our own bar as a modal) and how long
//  it waited before appearing. The bar went on 2026-09-10 (a progress bar is a singleton another
//  plug-in may own; contending for it took InDesign down twice - KIDMCPUIMenuBar.cpp, NoteBusyWait),
//  and nothing has read either since. With it went the only Cancel a PERSON could press while a
//  script holds the main thread; cancel_script remains for Claude.

#define kKIDMCPVersion		"0.1.2"		// The PRODUCT's version - the same number in both halves. It shows up in the About box, in both .rc FileVersion fields and in both PluginVersion resources. Not kSDKDefPluginVersionString: that is the SDK's own version (21.0.0.192), it says nothing about this plug-in, and rc.exe renders it as 21".0".0".192 because the macro carries quoting of its own. Measured on the first build, 2026-08-24. 0.1.0 = the first scripts-only prototype (2026-12-10); 0.1.1 = that edition after its bug and security review; 0.1.1.5 = the edition whose source was published (2026-12-11); 0.1.2 = text.kesPageReferences, missing glyphs judged as InDesign draws them, scraps that leave no file behind (2026-12-12).
#define kKIDMCPAuthor		"KohakuNekotarou"	// Author, for the About box.

// The model half's internal name and PluginID.
//
// ***** THESE ARE HERE BECAUSE THE UI HALF HAS TO NAME THEM. ***** KIDMCPUI declares a
//  PluginDependency on the model half (KIDMCPUI.fr), which spells out the plug-in it cannot work
//  without - by ID and by name. Both halves therefore have to know the same two values, so they
//  are defined once, here. Same move KCM (then KESCM) made on 2026-08-15, in KCMBoundaryID.h.
// The dependency is ONE-WAY: UI -> model. The model half must never name KIDMCPUI's PluginID.
#define kKIDMCPPluginName	"KohakuInDesignMCP"		// Internal name. Measured on 2026-08-26, when the plug-in was renamed from KohakuConsole: it reaches exactly two places - the .rc InternalName, and the name half of KIDMCPUI.fr PluginDependency, where kKIDMCPPluginID does the matching and this string is only what a person reads in the Missing Plug-in dialog. Renaming it is therefore safe HERE, and only here: this plug-in declares no PluginName resource and writes nothing into documents, so no saved file remembers the old spelling. A plug-in that persists data into documents (KCM does) must not follow this. Not the name of the file on disk - that is kKIDMCPFileName in KIDMCPID.h.

#define kKIDMCPPrefixNumber	0x1EA800			// Adobe registered the band 0x1EA800-0x1EA8FF to this product = 256 slots in every ID space - all the model half's since 2026-11-06, when a second band, 0x1EB700-0x1EB7FF, came for KIDMCPUI. Until then the halves split this band down the middle (KIDMCPUI from 0x1EA880). +128 to +255 held KIDMCPUI's IDs until that day: the model declares no ActionIDs, so the old ones there (2009216 + N) stay unused - a keyboard shortcut set may still name them.
#define kKIDMCPPrefix		RezLong(kKIDMCPPrefixNumber)			// The unique numeric prefix for all object model IDs for the model half.
#define kKIDMCPStringPrefix	SDK_DEF_STRINGIZE(kKIDMCPPrefixNumber)	// The string equivalent of that prefix. String keys have to be unique across the whole application (guide vol2-12:71), so they carry the prefix.

DECLARE_PMID(kPlugInIDSpace, kKIDMCPPluginID, kKIDMCPPrefix + 0)

// ***** WHAT THE MENU-BAR COLUMN IS CALLED. BOTH HALVES WRITE THIS, SO IT LIVES HERE. *****
//  (2026-08-27)
//
//  Exactly two things are shared, and only because both halves genuinely produce them:
//    - the MODEL half builds the token the column should currently carry (KIDMCPMenuBar.cpp)
//    - the UI half puts the starting one in its string table, and compares against it to decide
//      whether anything needs rebuilding (KIDMCPUIMenuBar.cpp)
//  Spelled twice they drift, and the drift shows as a column that renames itself the moment the
//  door opens.
//
//  EVERYTHING ELSE ABOUT THE COLUMN BELONGS TO THE UI HALF AND LIVES IN KIDMCPUIID.h - its
//   path, its position, the ActionIDs on it, where those sit within it. They were briefly here,
//   on 2026-08-27, while the model half was rebuilding the column itself. When that moved to the
//   UI half where it belongs (see IKIDMCPMenuBarState.h), the model stopped needing to name a
//   single one of them, and they went back.
//   A shared header is for what both halves WRITE - not for what one half happened to need once.
//
//  ***** THE TITLE IS THE MESSAGE. ***** A column carries no ActionID, so nothing can rename it
//  the way SetNthActionName renames an item - its title is a TOKEN IN ITS OWN PATH. Changing it
//  means removing the column and adding it back under a different token, which is practical
//  rather than theoretical: MEASURED 2026-08-27 at 25ms per rebuild, with the new title on the
//  menu bar immediately.
//  A token the string table has no entry for is displayed VERBATIM - which is what lets a
//   status be written straight into the path - so a runtime title must never contain ":" (it
//   separates path levels) or "&" (it marks the mnemonic letter).
//
//  "KMCP" (2026-10-03): this sits on the menu bar permanently, and a Japanese
//   menu bar wraps to a second row when its columns are wider than the room left of the
//   Application Bar. It was "KohakuMCP" until then - the name the server is REGISTERED as
//   (claude mcp add --transport http KohakuMCP ...), which stays as it was; the menu bar and /mcp
//   no longer show the same word.
#define kKIDMCPMenuBarName			"KMCP"
#define kKIDMCPMenuBarTitleKey		kKIDMCPStringPrefix "kKIDMCPMenuBarTitleKey"

//  THE TITLE THE COLUMN CARRIES BEFORE ANYTHING HAS HAPPENED, spelled once because BOTH halves
//   have to recognise it: the model RETURNS it for the closed state, and the UI half has to be
//   able to SPOT it, so that the "rebuild" it would otherwise do at start-up - which changes no
//   pixel - does not happen at all.
//  WHY THAT MATTERS - MEASURED 2026-08-29. The .fr declares the column under a string KEY that
//   the table renders as exactly these words. Identical on screen, unequal as strings: so the
//   first Rebuild believed it had work to do. It runs BEFORE the resource-driven registration has
//   installed the column, so its removal hit nothing and its adds made a second column - and when
//   the resources arrived the bar CARRIED EVERY ITEM TWICE (three ActionIDs, six menu items, read
//   out of the DOM). It healed the moment the door opened, which is why nobody caught it: the
//   doubled state exists only between start-up and the first real title change.
//  AND THE OBVIOUS FIX IS THE WRONG ONE. Starting the UI's token from this literal instead of
//   the key was tried the same day: RemoveSubmenuAndChildren matches the path AS REGISTERED, not
//   as displayed, so removing "Main:KohakuMCP_OFF:" left the .fr's key-path column alone and
//   opening the door produced TWO columns. => This constant is for RECOGNISING the state, never
//   for addressing the menu.
#define kKIDMCPMenuBarClosedTitle	kKIDMCPMenuBarName "_OFF"

//  THE TWO TITLES WHILE THE DOOR IS OPEN (2026-09-02). Spelled here because both halves need
//   them: the model RETURNS one of them, and the UI half has to be able to REMOVE a column
//   registered under either (KIDMCPUIMenuBar.cpp clears every path the column can be at).
//   "Connected" is decided by KIDMCPClientWatch - the client's PROCESS is alive and it holds an
//   event stream - not by the stream alone; see that header for the three days that taught it.
#define kKIDMCPMenuBarNotConnectedTitle	kKIDMCPMenuBarName "_NotConnected"
#define kKIDMCPMenuBarConnectedTitle	kKIDMCPMenuBarName "_Connected"

//  THE TITLE WHILE CLAUDE IS DRIVING INDESIGN (2026-10-07 - in English, "Operating"):
//   a tool call is running, or one ended less than KIDMCPMenuBar::kTestingWindowMs
//   ago. No ":" and no "&" in it (the rule above). It changes when the testing STARTS and when it ENDS, never per call
//   or per second - the 08-30 "_Working_<N>s" record (KIDMCPMenuBar.h) is why.
#define kKIDMCPMenuBarOperatingTitle	kKIDMCPMenuBarName "_Operating"

//  THE COLUMN TAKEN OFF THE MENU BAR (2026-10-29 -
//   for a screenshot or a recording of a plug-in at work, where "KMCP_Operating" is no part of the picture). NEVER SHOWN:
//   the model half answers it only while title own_ui='hide' holds (KIDMCPMenuBar::SetColumnHidden), and the UI half
//   clears the column on it and adds nothing back - and hides the Blue Pencil's slot in the toolbox with it
//   (KIDMCPUIMenuBar.cpp). Spelled here because both halves need it; no ":" and no "&" in it, so a UI half older than
//   this, which would put it on the bar, still shows a legal title.
#define kKIDMCPMenuBarHiddenToken		kKIDMCPMenuBarName "_Hidden"

//  RETIRED THE SAME DAY: a Japanese title ("KMCP_" and the word for testing) was this one for its first afternoon, and is cleared like the other retired
//   titles below - a column left under it by that build is still in SavedData. Spelled as UTF-8 bytes so the source's
//   own encoding cannot change it: titles travel as UTF-8 (KIDMCPMenuBarState::GetTitleToken, the UI half's AsPath).
#define kKIDMCPMenuBarRetiredTestingTitle	kKIDMCPMenuBarName "_\xE3\x83\x86\xE3\x82\xB9\xE3\x83\x88\xE4\xB8\xAD"

//  RETIRED: "KohakuMCP_ON" was the open-door title until 2026-09-02. It was never a constant - the
//   model half built it inline - and it is spelled here now only so the UI half can still clear a
//   column left standing under it (a reload over a session that showed it). Nothing produces it.
//  RETIRED (2026-10-03): the three titles under the old name, cleared for the same reason - the menu
//   bar is kept in SavedData, so a column added under "KohakuMCP_..." before the rename is still there
//   when the renamed plug-in starts. Nothing produces them.
#define kKIDMCPMenuBarRetiredName			"KohakuMCP"
#define kKIDMCPMenuBarRetiredOnTitle		kKIDMCPMenuBarRetiredName "_ON"
#define kKIDMCPMenuBarRetiredClosedTitle		kKIDMCPMenuBarRetiredName "_OFF"
#define kKIDMCPMenuBarRetiredNotConnectedTitle	kKIDMCPMenuBarRetiredName "_NotConnected"
#define kKIDMCPMenuBarRetiredConnectedTitle	kKIDMCPMenuBarRetiredName "_Connected"


// Missing plug-in: (see the ExtraPluginInfo resource in each half)
#define kKIDMCPMissingPluginURLValue	kSDKDefPartnersStandardValue_enUS	// URL displayed in Missing Plug-in dialog
#define kKIDMCPMissingPluginAlertValue	kSDKDefMissingPluginAlertValue		// Message displayed in Missing Plug-in dialog

#endif // __KIDMCPBoundaryID_h__
