//========================================================================================
//
//  KIDMCPWriteSafely.h - a file written beside the one asked for, then put in its place (2026-12-11, findings F-4, F-7).
//
//  The writers of an export (a TIFF, a WebP, kesInflate's file) write whole into a file of their own beside the one asked for,
//  and put it in place only when it is whole, so a file that was there is replaced in one step or left as it was.
//  - The file beside is a name no file has: "<file>.<8 hex digits>.kes-new", made empty with CREATE_NEW. A file a person keeps
//    under "<file>.kes-new" is never opened, emptied or taken away (it was, before: the one name was written over). The file's
//    own name is cut to 200 characters in it: a name as long as Windows takes (255) is written too.
//  - A name Windows keeps no file of its own under is refused before anything is made: one with a colon in it (a stream of
//    another file - "x.tif:s" left an empty x.tif behind) and a device's (NUL, CON, COM1 ... - Windows itself is asked).
//  - A file that is there is replaced with ReplaceFileW, which keeps what Windows keeps of it - its creation time, its
//    permissions - and its attributes are set back after (hidden stayed hidden only so). One that is not there is moved in.
//    The file replaced goes aside first under "<file>.<8 hex digits>.kes-old": when Windows moves it there but cannot move the
//    new one in, the new one is moved in after it, or it is put back - target is never left with nothing at its name.
//  - A link (a symbolic link, a junction on the way) is followed: the file it leads to is written, and the link stays.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPWriteSafely_h__
#define __KIDMCPWriteSafely_h__

#include <cstddef>
#include <string>

namespace KIDMCPWriteSafely
{
	/** Where target really is: a link on the way followed when the file is there; target itself when it is not. */
	std::wstring RealPath(const std::wstring& target);

	/** A file of this call's own beside target (RealPath's), made empty: fresh is its path. false with why when none could be made,
		or target's name is not one a file is kept under. */
	bool MakeBeside(const std::wstring& target, std::wstring& fresh, std::string& why);

	/** fresh, written whole, put where target (RealPath's) is - in one step. When it cannot be, fresh is taken away and why says so. */
	bool PutInPlace(const std::wstring& fresh, const std::wstring& target, std::string& why);

	/** bytes written whole to target: MakeBeside, written, PutInPlace. false with why; target is as it was then - unless why says
		the file that was there is left beside it (its name ending .kes-old: PutInPlace could neither replace it nor put it back). */
	bool WriteWhole(const std::wstring& target, const unsigned char* bytes, size_t size, std::string& why);
}

#endif // __KIDMCPWriteSafely_h__

// End, KIDMCPWriteSafely.h.
