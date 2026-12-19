//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - see KIDMCPPurgeWatch.h.
//
//  NOTHING THAT TRAVELS TO THE CALLER CARRIES A NON-ASCII CHARACTER.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IMemoryManager.h"
#include "ISession.h"				// GetExecutionContextSession - where the memory manager is (LayerPanelUtils.cpp asks it so)

#include <windows.h>				// GetTickCount64 - when the last purge of a level came
#include <atomic>
#include <sstream>

// Project includes:
#include "KIDMCPPurgeWatch.h"

namespace
{

const int kLevels = 6;		// IMemoryManager::kSwitchingDocuments (0) .. kReleaseEverything (5)

// Static storage: zero before anything runs, whatever std::atomic's default constructor does.
std::atomic<uint32>	gCount[kLevels];
std::atomic<uint64>	gLast[kLevels];
bool				gWatching = false;		// Startup / Shutdown - the main thread

// The level names metrics action=purge takes (KIDMCPMetrics LevelOf), so a reader can ask for the same purge by name.
const char* const kLevelNames[kLevels] = { "switching-documents", "switching-applications", "low-memory-1",
										   "low-memory-2", "low-memory-3", "release-everything" };

/** THE HANDLER: counted, nothing let go - a plain function, as the memory manager takes one. */
void OnPurge(int32 level, void* /*refPtr*/, bool16 /*inGrowZone*/)
{
	if (level < 0 || level >= kLevels)
		return;
	gCount[level].fetch_add(1);
	gLast[level].store(::GetTickCount64());
}

}	// anonymous namespace


KIDMCPPurgeWatch::Counts::Counts()
{
	for (int i = 0; i < kLevels; ++i)
	{
		fCount[i] = 0;
		fLast[i]  = 0;
	}
}


void KIDMCPPurgeWatch::Startup()
{
	if (gWatching)
		return;
	InterfacePtr<IMemoryManager> memMgr(GetExecutionContextSession(), IID_IMEMORYMANAGER);
	if (memMgr == nil)
		return;
	// bGrowZoneFailSafe kTrue: this handler is safe inside an allocation that failed (atomics, nothing allocated). The
	// grow zone is the Macintosh's; on Windows the flag changes nothing (IMemoryManager.h).
	memMgr->RegisterNewMemoryNotification(&OnPurge, nil, kTrue);
	gWatching = true;
}


void KIDMCPPurgeWatch::Shutdown()
{
	if (!gWatching)
		return;
	InterfacePtr<IMemoryManager> memMgr(GetExecutionContextSession(), IID_IMEMORYMANAGER);
	if (memMgr != nil)
		memMgr->UnregisterNewMemoryNotification(&OnPurge, nil);
	gWatching = false;
}


bool KIDMCPPurgeWatch::Watching()
{
	return gWatching;
}


KIDMCPPurgeWatch::Counts KIDMCPPurgeWatch::Now()
{
	Counts now;
	for (int i = 0; i < kLevels; ++i)
	{
		now.fCount[i] = gCount[i].load();
		now.fLast[i]  = gLast[i].load();
	}
	return now;
}


std::string KIDMCPPurgeWatch::LowMemoryBetween(const Counts& then, const Counts& now)
{
	const uint64 tick = ::GetTickCount64();
	std::ostringstream o;
	int named = 0;
	for (int i = IMemoryManager::kLowMemory1; i <= IMemoryManager::kReleaseEverything; ++i)
	{
		if (now.fCount[i] <= then.fCount[i])
			continue;
		const uint64 ago = (now.fLast[i] != 0 && tick >= now.fLast[i]) ? (tick - now.fLast[i]) / 1000 : 0;
		o << (named++ > 0 ? ", " : "") << kLevelNames[i] << " x" << (now.fCount[i] - then.fCount[i]) << " (last ";
		if (ago >= 120)
			o << ago / 60 << " min ago)";
		else
			o << ago << " s ago)";
	}
	return o.str();
}


uint32 KIDMCPPurgeWatch::LowMemoryCountBetween(const Counts& then, const Counts& now)
{
	uint32 total = 0;
	for (int i = IMemoryManager::kLowMemory1; i <= IMemoryManager::kReleaseEverything; ++i)
		if (now.fCount[i] > then.fCount[i])
			total += now.fCount[i] - then.fCount[i];
	return total;
}


const char* KIDMCPPurgeWatch::TrimSentence()
{
	// (Measured 2026-10-17 on 6 steps: low-memory-1 left 5, low-memory-2 left 4, low-memory-3 left 3, release-everything left 1,
	//  a switching purge all 6. Said in the answer until 2026-10-31 - in every ping on a machine short of memory.)
	return "Each LOW-MEMORY purge drops the OLDEST undo steps of every open document - nobody undid or cut them, and none "
		   "went to the redo side";
}

// End, KIDMCPPurgeWatch.cpp.
