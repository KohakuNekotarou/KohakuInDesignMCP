//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - InDesign's own memory purges, counted by level as they come (2026-10-17).
//
//  WHY. A LOW-MEMORY PURGE DROPS THE OLDEST UNDO STEPS OF EVERY OPEN DOCUMENT, and nothing in an undo history says it
//   was trimmed. Measured 2026-10-17 (metrics action=purge on a document of 6 undo steps): switching-documents and
//   switching-applications left all 6; low-memory-1 left 5, low-memory-2 left 4, low-memory-3 left 3, release-everything
//   left 1. On this 8 GB machine InDesign purged on its own every few minutes, and each time a test lost steps it had made:
//   arrow keys alone lost them, and only at the moments the purge counters moved. It was read as another plug-in's fault for an
//   evening, and since 2026-08-26 as "InDesign cuts the undo history at script boundaries" (6 became 3, 7 became 1 - the
//   numbers of low-memory-3 and release-everything). A script allocates and may bring a purge on; the purge is what trims.
//  A PURGE HANDLER OF INDESIGN'S OWN KIND (IMemoryManager::RegisterNewMemoryNotification - the memory manager calls every
//   handler on each PurgeObjects, asking the caches to let go). This one lets nothing go: it counts, per level, with the
//   time of the last. Atomics only, nothing allocated: a purge comes when memory is short, possibly inside an allocation
//   that failed, and on whichever thread ran short.
//  THE MAIN SESSION'S MEMORY MANAGER - registered from KIDMCPStartupShutdown, which runs on the main thread only. No SDK
//   sample registers a handler (grep, 2026-10-17); the header is the contract.
//
//========================================================================================

#ifndef __KIDMCPPurgeWatch_h__
#define __KIDMCPPurgeWatch_h__

#include <string>

namespace KIDMCPPurgeWatch
{
	/** One reading: how many purges came at each IMemoryManager::PurgeLevel since Startup (0 switching-documents ..
		5 release-everything), and when the last of each came (GetTickCount64; 0 = never). Kept by a reader and compared
		with a later one. */
	struct Counts
	{
		uint32	fCount[6];
		uint64	fLast[6];
		Counts();
	};

	/** Registers the handler with the session's memory manager. Main thread (KIDMCPStartupShutdown::Startup). */
	void Startup();

	/** Unregisters it - before this DLL goes, or InDesign's next purge would call code that is no longer there. */
	void Shutdown();

	/** Whether the handler is registered. False when the memory manager could not be reached at Startup: every reading is
		then all zeros, and a reader must not take that for "no purge". */
	bool Watching();

	/** The counts now. Any thread. */
	Counts Now();

	/** The LOW-MEMORY purges (low-memory-1, -2, -3 and release-everything - the levels that drop undo steps) between two
		readings: "low-memory-3 x1 (12 s ago), release-everything x1 (3 s ago)". "" when there were none. */
	std::string LowMemoryBetween(const Counts& then, const Counts& now);

	/** How many of those there were, all four levels together - the number LowMemoryBetween's levels add up to (2026-10-28,
		proposal 19: a reader that summed the levels off the sentence missed release-everything). */
	uint32 LowMemoryCountBetween(const Counts& then, const Counts& now);

	/** What a low-memory purge does to an undo history, as measured - one sentence, for a reader who sees steps gone. */
	const char* TrimSentence();
}

#endif // __KIDMCPPurgeWatch_h__

// End, KIDMCPPurgeWatch.h.
