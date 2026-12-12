//========================================================================================
//
//  KIDMCPWriteSafely.cpp - see KIDMCPWriteSafely.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"
#include "KIDMCPWriteSafely.h"
#include "KIDMCPDiag.h"				// KIDMCP_DIAG_FAULT - the test build's switches write-replace-moved, write-move-in-fails,
									//  write-put-back-fails
#include <windows.h>
#include <cstdio>

namespace
{
/** "\\?\C:\a" as "C:\a", "\\?\UNC\server\share" as "\\server\share" - GetFinalPathNameByHandleW's form, given back as a
	path every writer takes (InDesign's own TIFF writer is handed this name). */
std::wstring WithoutPrefix(const std::wstring& path)
{
	if (path.compare(0, 8, L"\\\\?\\UNC\\") == 0)
		return L"\\\\" + path.substr(8);
	if (path.compare(0, 4, L"\\\\?\\") == 0)
		return path.substr(4);
	return path;
}

/** Eight hex digits that differ from call to call and from process to process. */
std::wstring Tag(unsigned attempt)
{
	static volatile LONG counter = 0;
	const unsigned long long mixed = (static_cast<unsigned long long>(::GetCurrentProcessId()) << 32)
		^ ::GetTickCount64() ^ (static_cast<unsigned long long>(::InterlockedIncrement(&counter)) * 0x9E3779B97F4A7C15ull)
		^ (static_cast<unsigned long long>(attempt) << 48);
	wchar_t text[16] = { 0 };
	::swprintf_s(text, L"%08x", static_cast<unsigned>((mixed ^ (mixed >> 29) ^ (mixed >> 47)) & 0xFFFFFFFFu));
	return text;
}

/** The attributes a file keeps across a replacement: the ones a writer may set, read-only aside (a read-only file is refused). */
const DWORD kKept = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;

bool Exists(const std::wstring& path)
{
	return ::GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

/** Where a path's own name begins: after its last \ or /. */
size_t NameAt(const std::wstring& path)
{
	const size_t at = path.find_last_of(L"\\/");
	return (at == std::wstring::npos) ? 0 : at + 1;
}

/** Whether Windows keeps a file of its own under this path's name.
	Not one with a colon in it: that names a stream of another file, and the file made beside "x.tif:s" was a stream of x.tif -
	taken away again, with x.tif left behind empty (measured 2026-12-13).
	Not a device's - NUL, CON, COM1 ...: Windows itself is asked which names those are (GetFullPathNameW answers "\\.\NUL" for
	one; on Windows 10 "NUL.tif" is the device too, on Windows 11 a file). */
bool NamesAFile(const std::wstring& path)
{
	if (path.find(L':', NameAt(path)) != std::wstring::npos)
		return false;
	const DWORD length = ::GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
	if (length == 0)
		return true;		// (not a path Windows reads: making the file says so)
	std::wstring full(length, L'\0');
	const DWORD got = ::GetFullPathNameW(path.c_str(), length, &full[0], nullptr);
	return !(got > 0 && got < length && full.compare(0, 4, L"\\\\.\\") == 0);
}

/** A name of this call's own beside real: "<real>.<tag><ending>", real's own name cut to 200 characters first - a name of 255
	is as long as Windows takes, and nothing could be added to one that long (measured 2026-12-13: a TIFF under a name of 254
	characters was refused). */
std::wstring Beside(const std::wstring& real, const std::wstring& tag, const wchar_t* ending)
{
	const size_t name = NameAt(real);
	size_t kept = real.size() - name;
	if (kept > 200)
	{
		kept = 200;
		if (real[name + kept - 1] >= 0xD800 && real[name + kept - 1] <= 0xDBFF)
			--kept;			// (not between the two halves of a character)
	}
	return real.substr(0, name + kept) + L"." + tag + ending;
}

/** real replaced by fresh, the file replaced moved to old (ReplaceFileW's backup). The test build's switch write-replace-moved
	stands in for Windows failing as ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 says it does: the file replaced moved aside, fresh not in. */
bool Replace(const std::wstring& real, const std::wstring& fresh, const std::wstring& old)
{
	return ::ReplaceFileW(real.c_str(), fresh.c_str(), old.c_str(), REPLACEFILE_IGNORE_MERGE_ERRORS, nullptr, nullptr) != 0;
}

/** fresh moved to real, where no file is now. The test build's switch write-move-in-fails refuses it, as a file held open would. */
bool MoveIn(const std::wstring& fresh, const std::wstring& real)
{
	return ::MoveFileExW(fresh.c_str(), real.c_str(), MOVEFILE_WRITE_THROUGH) != 0;
}

/** old moved back to real, where fresh could not go. The test build's switch write-put-back-fails refuses it too, as a file held
	open would - the one way to the answer that names the file left beside (.kes-old). */
bool PutBack(const std::wstring& old, const std::wstring& real)
{
	return ::MoveFileExW(old.c_str(), real.c_str(), MOVEFILE_WRITE_THROUGH) != 0;
}
}	// namespace


std::wstring KIDMCPWriteSafely::RealPath(const std::wstring& target)
{
	const HANDLE file = ::CreateFileW(target.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
									  FILE_FLAG_BACKUP_SEMANTICS, nullptr);
	if (file == INVALID_HANDLE_VALUE)
		return target;
	std::wstring real;
	const DWORD length = ::GetFinalPathNameByHandleW(file, nullptr, 0, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
	if (length > 0)
	{
		real.resize(length);
		const DWORD got = ::GetFinalPathNameByHandleW(file, &real[0], length, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
		real.resize((got > 0 && got < length) ? got : 0);
	}
	::CloseHandle(file);
	return real.empty() ? target : WithoutPrefix(real);
}


bool KIDMCPWriteSafely::MakeBeside(const std::wstring& target, std::wstring& fresh, std::string& why)
{
	const std::wstring real = RealPath(target);
	if (!NamesAFile(real))
	{
		fresh.clear();
		why = "its name is not one Windows keeps a file under - a colon in it, or a device's name (NUL, CON, COM1 ...):";
		return false;
	}
	for (unsigned attempt = 0; attempt < 16; ++attempt)
	{
		fresh = Beside(real, Tag(attempt), L".kes-new");
		const HANDLE file = ::CreateFileW(fresh.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file != INVALID_HANDLE_VALUE)
		{
			::CloseHandle(file);
			return true;
		}
		if (::GetLastError() != ERROR_FILE_EXISTS)
			break;
	}
	fresh.clear();
	why = "no file could be made beside it - a name Windows does not allow, or a folder that cannot be written?";
	return false;
}


bool KIDMCPWriteSafely::PutInPlace(const std::wstring& fresh, const std::wstring& target, std::string& why)
{
	const std::wstring real = RealPath(target);
	const DWORD was = ::GetFileAttributesW(real.c_str());
	bool put = false;
	bool keptAside = false;
	if (was == INVALID_FILE_ATTRIBUTES)
		put = ::MoveFileExW(fresh.c_str(), real.c_str(), MOVEFILE_WRITE_THROUGH) != 0;
	else if ((was & FILE_ATTRIBUTE_READONLY) == 0)
	{
		// THE FILE REPLACED GOES ASIDE UNDER A NAME OF THIS CALL'S OWN (ReplaceFileW's backup). Without one, ReplaceFileW can fail
		//  with that file gone (ERROR_UNABLE_TO_MOVE_REPLACEMENT: "the replaced file no longer exists") or under a name of Windows'
		//  choosing (ERROR_UNABLE_TO_MOVE_REPLACEMENT_2) - nothing left at target. With one, it is where it can be put back.
		const std::wstring old = Beside(real, Tag(0), L".kes-old");
		put = Replace(real, fresh, old);
		if (!put && !Exists(real) && Exists(old))
		{
			// Moved aside, fresh not moved in (ERROR_UNABLE_TO_MOVE_REPLACEMENT_2): move it in now - or the old one back.
			put = MoveIn(fresh, real);
			if (!put)
				PutBack(old, real);
		}
		if (put || Exists(real))
			::DeleteFileW(old.c_str());		// (none there when nothing was moved aside)
		else
			keptAside = Exists(old);		// it could not be put back either: left beside, never deleted
		if (put)
			::SetFileAttributesW(real.c_str(), ((was & kKept) != 0) ? (was & kKept) : FILE_ATTRIBUTE_NORMAL);
	}
	if (!put)
	{
		::DeleteFileW(fresh.c_str());
		why = keptAside
			? "the file could not be replaced, and the one that was there could not be put back - it is beside it, its name ending .kes-old"
			: "the file could not be replaced - read-only, or open in another program?";
	}
	return put;
}


bool KIDMCPWriteSafely::WriteWhole(const std::wstring& target, const unsigned char* bytes, size_t size, std::string& why)
{
	std::wstring fresh;
	if (!MakeBeside(target, fresh, why))
		return false;
	const HANDLE file = ::CreateFileW(fresh.c_str(), GENERIC_WRITE, 0, nullptr, TRUNCATE_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	bool ok = (file != INVALID_HANDLE_VALUE);
	size_t done = 0;
	while (ok && done < size)
	{
		const size_t left = size - done;
		const DWORD chunk = static_cast<DWORD>(left < (64u * 1024u * 1024u) ? left : (64u * 1024u * 1024u));
		DWORD written = 0;
		ok = ::WriteFile(file, bytes + done, chunk, &written, nullptr) != 0 && written > 0;
		done += written;
	}
	if (file != INVALID_HANDLE_VALUE && ::CloseHandle(file) == 0)
		ok = false;
	if (!ok)
	{
		::DeleteFileW(fresh.c_str());
		why = "it could not be written whole - a full disk?";
		return false;
	}
	return PutInPlace(fresh, target, why);
}

// End, KIDMCPWriteSafely.cpp.
