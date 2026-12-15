//========================================================================================
//
//  KIDMCPClipboard.cpp - see KIDMCPClipboard.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include <windows.h>
#include <sstream>
#include <string>
#include <vector>

#include <atomic>

#include "KIDMCPClipboard.h"

namespace
{
	struct Format
	{
		UINT						fId;
		std::string					fName;
		std::vector<unsigned char>	fBytes;
		bool						fEmf;		// CF_ENHMETAFILE, kept as its bits
	};

	struct Kept
	{
		std::vector<Format>	fFormats;
		std::string			fSkipped;		// formats not kept, named
		DWORD				fSequence;		// GetClipboardSequenceNumber when saved
		SYSTEMTIME			fWhen;
		size_t				fBytes;
		bool				fOurs;			// TextIsOurs when saved - a restore of it is this plug-in's put (2026-12-15)
		Kept() : fSequence(0), fBytes(0), fOurs(false) { ::ZeroMemory(&fWhen, sizeof(fWhen)); }
	};
	// A STACK, four deep (2026-10-28): a test that keeps the person's clipboard may itself test a save and a restore - one
	//  slot would let the inner save overwrite the person's. save pushes, restore puts the newest back and drops it.
	std::vector<Kept> gStack;		// the worker only (the tool runs there - one worker, so one call at a time)
	const size_t kMostDepth = 4;

	const size_t kMostBytes = 64u * 1024u * 1024u;	// a picture copied at full size can be large; past this nothing is kept

	std::wstring Wide(const std::string& s)
	{
		if (s.empty())
			return std::wstring();
		const int n = ::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nil, 0);
		std::wstring w(static_cast<size_t>(n > 0 ? n : 0), L'\0');
		if (n > 0)
			::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
		return w;
	}

	std::string Utf8(const wchar_t* w)
	{
		if (w == nil || *w == 0)
			return std::string();
		const int n = ::WideCharToMultiByte(CP_UTF8, 0, w, -1, nil, 0, nil, nil);
		std::string s(static_cast<size_t>(n > 0 ? n - 1 : 0), '\0');
		if (n > 1)
			::WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nil, nil);
		return s;
	}

	std::string NameOf(UINT id)
	{
		switch (id)
		{
			case CF_TEXT:			return "CF_TEXT";
			case CF_BITMAP:			return "CF_BITMAP";
			case CF_METAFILEPICT:	return "CF_METAFILEPICT";
			case CF_SYLK:			return "CF_SYLK";
			case CF_DIF:			return "CF_DIF";
			case CF_TIFF:			return "CF_TIFF";
			case CF_OEMTEXT:		return "CF_OEMTEXT";
			case CF_DIB:			return "CF_DIB";
			case CF_PALETTE:		return "CF_PALETTE";
			case CF_RIFF:			return "CF_RIFF";
			case CF_WAVE:			return "CF_WAVE";
			case CF_UNICODETEXT:	return "CF_UNICODETEXT";
			case CF_ENHMETAFILE:	return "CF_ENHMETAFILE";
			case CF_HDROP:			return "CF_HDROP";
			case CF_LOCALE:			return "CF_LOCALE";
			case CF_DIBV5:			return "CF_DIBV5";
			case CF_OWNERDISPLAY:	return "CF_OWNERDISPLAY";
			default:				break;
		}
		wchar_t name[256] = { 0 };
		if (::GetClipboardFormatNameW(id, name, 255) > 0)
			return "\"" + Utf8(name) + "\"";
		std::ostringstream o;
		o << "format " << id;
		return o.str();
	}

	// A GDI object, not memory - not copied as bytes (KIDMCPClipboard.h). CF_ENHMETAFILE is taken as its bits instead.
	bool IsHandleFormat(UINT id)
	{
		return id == CF_BITMAP || id == CF_PALETTE || id == CF_METAFILEPICT || id == CF_OWNERDISPLAY || id == CF_DSPBITMAP
			|| id == CF_DSPMETAFILEPICT || id == CF_DSPENHMETAFILE;
	}

	// The clipboard is shared: another program may hold it open for a moment. A few tries, a few ms apart.
	bool Open(HWND owner)
	{
		for (int i = 0; i < 20; ++i)
		{
			if (::OpenClipboard(owner) != FALSE)
				return true;
			::Sleep(25);
		}
		return false;
	}

	/** DOES THE CLIPBOARD'S OWNER ANSWER (2026-10-28)? Reading a format its owner renders on demand, and emptying the
		clipboard, both SEND the owner a message and wait for it - the first day an owner that was not answering (a test
		script blocked waiting for this very call) held InDesign for a minute. Asked with WM_NULL and half a second; an owner
		that does not answer is refused, nothing done. InDesign's own window answers when its main thread is free. */
	bool OwnerAnswers(std::string& why)
	{
		const HWND owner = ::GetClipboardOwner();
		if (owner == nil)
			return true;
		DWORD_PTR result = 0;
		if (::SendMessageTimeoutW(owner, WM_NULL, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 500, &result) != 0)
			return true;
		DWORD pid = 0;
		::GetWindowThreadProcessId(owner, &pid);
		why = (pid == ::GetCurrentProcessId())
			? "the clipboard is InDesign's and its main thread did not answer within 0.5 s (busy - a script running?)"
			: "the clipboard's owner - another program - did not answer within 0.5 s (busy, hung, or waiting for this call)";
		return false;
	}

	std::string OwnerText()
	{
		const HWND owner = ::GetClipboardOwner();
		if (owner == nil)
			return "no owner";
		DWORD pid = 0;
		::GetWindowThreadProcessId(owner, &pid);
		return pid == ::GetCurrentProcessId() ? "owned by InDesign" : "owned by another program";
	}

	std::string Clock(const SYSTEMTIME& t)
	{
		char text[16] = { 0 };
		std::snprintf(text, sizeof(text), "%02u:%02u:%02u", t.wHour, t.wMinute, t.wSecond);
		return text;
	}

	std::string KeptLine()
	{
		if (gStack.empty())
			return "saved: nothing (clipboard action=save keeps it)";
		const Kept& top = gStack.back();
		std::ostringstream o;
		o << "saved: " << gStack.size() << " deep; the newest " << top.fFormats.size() << " format(s), " << top.fBytes
		  << " bytes, at " << Clock(top.fWhen);
		const DWORD now = ::GetClipboardSequenceNumber();
		o << (now == top.fSequence ? " - the clipboard has not changed since" : " - the clipboard HAS CHANGED since");
		return o.str();
	}

	bool Status(std::string& out)
	{
		std::ostringstream o;
		if (!Open(nil))
		{
			out = "the clipboard is held open by another program - nothing could be read; try again";
			return false;
		}
		int count = 0;
		std::ostringstream list;
		// NAMES ONLY - no sizes: GetClipboardData on a format its owner renders on demand makes the owner render it (an
		//  InDesign copy's formats can be), and a look should cause nothing. save reads the data and says its size.
		for (UINT id = ::EnumClipboardFormats(0); id != 0; id = ::EnumClipboardFormats(id))
		{
			++count;
			list << "\n  " << NameOf(id);
		}
		::CloseClipboard();
		o << "clipboard: " << count << " format(s), " << OwnerText() << " (contents are not shown - format names only)"
		  << list.str() << "\n" << KeptLine();
		out = o.str();
		return true;
	}

	// (Defined below, with the text's own reading - a restore asks them too, 2026-12-15.)
	extern std::atomic<DWORD> gPutSequence;
	bool TextIsOurs();

	bool Save(std::string& out)
	{
		if (gStack.size() >= kMostDepth)
		{
			out = "NOT SAVED: four are saved already - restore or forget one first.";
			return false;
		}
		std::string why;
		if (!OwnerAnswers(why))
		{
			out = "NOT SAVED: " + why + " - reading its formats would wait on it. Nothing was saved; try again.";
			return false;
		}
		if (!Open(nil))
		{
			out = "the clipboard is held open by another program - nothing was saved; try again";
			return false;
		}
		Kept kept;
		kept.fSequence = ::GetClipboardSequenceNumber();
		kept.fOurs = TextIsOurs();
		::GetLocalTime(&kept.fWhen);
		bool hasUnicode = false;
		for (UINT id = ::EnumClipboardFormats(0); id != 0; id = ::EnumClipboardFormats(id))
			if (id == CF_UNICODETEXT)
				hasUnicode = true;
		std::ostringstream skipped;
		bool tooLarge = false;
		for (UINT id = ::EnumClipboardFormats(0); id != 0 && !tooLarge; id = ::EnumClipboardFormats(id))
		{
			// Windows makes CF_TEXT and CF_OEMTEXT again from CF_UNICODETEXT - kept once, as the Unicode.
			if (hasUnicode && (id == CF_TEXT || id == CF_OEMTEXT))
				continue;
			if (IsHandleFormat(id))
			{
				skipped << (skipped.tellp() > 0 ? ", " : "") << NameOf(id);
				continue;
			}
			const HANDLE h = ::GetClipboardData(id);
			if (h == nil)
			{
				skipped << (skipped.tellp() > 0 ? ", " : "") << NameOf(id) << " (not rendered)";
				continue;
			}
			Format f;
			f.fId = id;
			f.fName = NameOf(id);
			f.fEmf = (id == CF_ENHMETAFILE);
			if (f.fEmf)
			{
				const UINT size = ::GetEnhMetaFileBits(static_cast<HENHMETAFILE>(h), 0, nil);
				f.fBytes.resize(size);
				if (size > 0)
					::GetEnhMetaFileBits(static_cast<HENHMETAFILE>(h), size, &f.fBytes[0]);
			}
			else
			{
				const SIZE_T size = ::GlobalSize(h);
				const void* p = ::GlobalLock(h);
				if (p != nil && size > 0)
					f.fBytes.assign(static_cast<const unsigned char*>(p), static_cast<const unsigned char*>(p) + size);
				if (p != nil)
					::GlobalUnlock(h);
			}
			kept.fBytes += f.fBytes.size();
			if (kept.fBytes > kMostBytes)
				tooLarge = true;
			kept.fFormats.push_back(f);
		}
		::CloseClipboard();
		if (tooLarge)
		{
			std::ostringstream o;
			o << "NOT SAVED: the clipboard holds more than " << kMostBytes / (1024 * 1024) << " MB - nothing is kept (any "
				 "earlier save is kept as it was).";
			out = o.str();
			return false;
		}
		kept.fSkipped = skipped.str();
		gStack.push_back(kept);
		std::ostringstream o;
		o << "saved " << kept.fFormats.size() << " format(s), " << kept.fBytes << " bytes (" << OwnerText() << ") - "
		  << gStack.size() << " deep now";
		if (!kept.fSkipped.empty())
			o << " - NOT kept: " << kept.fSkipped << " (Windows makes a bitmap again from the DIB; the others are GDI "
				 "objects)";
		o << ". restore puts it back.";
		out = o.str();
		return true;
	}

	// The owner a clipboard this tool fills needs: with no window, EmptyClipboard leaves no owner and SetClipboardData fails.
	// A message-only window of the call's own, destroyed at the end - what it set stays (nothing is rendered on demand).
	HWND MakeOwner()
	{
		return ::CreateWindowExW(0, L"STATIC", L"KIDMCPClipboard", 0, 0, 0, 0, 0, HWND_MESSAGE, nil, ::GetModuleHandleW(nil),
								 nil);
	}

	bool Restore(std::string& out)
	{
		if (gStack.empty())
		{
			out = "nothing is saved - clipboard action=save first. Nothing was changed.";
			return false;
		}
		const Kept gKept = gStack.back();		// the newest; dropped once it is set back
		std::string why;
		if (!OwnerAnswers(why))
		{
			out = "NOT RESTORED: " + why + " - emptying the clipboard would wait on it. Nothing was changed and the save is "
				  "kept; try again.";
			return false;
		}
		const HWND owner = MakeOwner();
		if (owner == nil)
		{
			out = "no window could be made to own the clipboard - nothing was changed";
			return false;
		}
		if (!Open(owner))
		{
			::DestroyWindow(owner);
			out = "the clipboard is held open by another program - nothing was changed; try again";
			return false;
		}
		const DWORD changes = ::GetClipboardSequenceNumber() - gKept.fSequence;
		::EmptyClipboard();
		int set = 0;
		std::ostringstream failed;
		for (size_t i = 0; i < gKept.fFormats.size(); ++i)
		{
			const Format& f = gKept.fFormats[i];
			HANDLE h = nil;
			if (f.fEmf)
				h = f.fBytes.empty() ? nil : ::SetEnhMetaFileBits(static_cast<UINT>(f.fBytes.size()), &f.fBytes[0]);
			else
			{
				HGLOBAL g = ::GlobalAlloc(GMEM_MOVEABLE, f.fBytes.empty() ? 1 : f.fBytes.size());
				void* p = (g != nil) ? ::GlobalLock(g) : nil;
				if (p != nil)
				{
					if (!f.fBytes.empty())
						::memcpy(p, &f.fBytes[0], f.fBytes.size());
					::GlobalUnlock(g);
					h = g;
				}
				else if (g != nil)
					::GlobalFree(g);
			}
			if (h != nil && ::SetClipboardData(f.fId, h) != nil)
				++set;
			else
			{
				failed << (failed.tellp() > 0 ? ", " : "") << f.fName;
				if (h != nil)
				{
					if (f.fEmf)	::DeleteEnhMetaFile(static_cast<HENHMETAFILE>(h));
					else		::GlobalFree(h);
				}
			}
		}
		::CloseClipboard();
		// WHAT WAS OURS WHEN SAVED IS OURS AGAIN (2026-12-15): the owner, a window of this call's, is destroyed below, so a restore
		//  of InDesign's own copy would read as another program's - and a person's copy from another program, put back, must
		//  not read as ours (a save and a restore through the door would hand it on: KIDMCPPasteGuard).
		if (gKept.fOurs && set > 0)
			gPutSequence = ::GetClipboardSequenceNumber();
		::DestroyWindow(owner);
		gStack.pop_back();
		std::ostringstream o;
		o << "restored " << set << " of " << gKept.fFormats.size() << " format(s), " << gKept.fBytes << " bytes - the "
			 "clipboard as saved at " << Clock(gKept.fWhen) << " (it had changed " << changes << " time(s) since)";
		if (!failed.str().empty())
			o << ". NOT SET: " << failed.str();
		if (!gKept.fSkipped.empty())
			o << ". Never kept: " << gKept.fSkipped;
		o << ". " << (gStack.empty() ? std::string("Nothing more is saved.")
									 : std::to_string(gStack.size()) + " more saved below it - the next restore puts that back.");
		out = o.str();
		return failed.str().empty();
	}
}

namespace
{
	/** (2026-11-23, KIDMCPOutside.h) The clipboard's sequence number right after THIS PLUG-IN put a text on it (the tool's
		set_text from=another_app, a script's app.kesClipboardText = ..., and since 2026-12-15 a restore of a save that was ours
		when saved) - 0 when it has put none. Such a text is owned by
		nobody, as another program's copy can be, and is this server's own all the same: while the number stands, nothing
		else has touched the clipboard since. */
	std::atomic<DWORD> gPutSequence(0);

	/** The text on the clipboard now is one a call that came through the door may read: InDesign's own copy (the owner is a
		window of this process), or the text this plug-in itself put there last (gPutSequence). What a person copied in
		another program is neither. Asks nothing of the owner. */
	bool TextIsOurs()
	{
		const HWND owner = ::GetClipboardOwner();
		DWORD pid = 0;
		if (owner != nil)
			::GetWindowThreadProcessId(owner, &pid);
		if (owner != nil && pid == ::GetCurrentProcessId())
			return true;
		const DWORD put = gPutSequence.load();
		return put != 0 && put == ::GetClipboardSequenceNumber();
	}

	/** (The tool's action=read_text stood here from 2026-10-28 to 2026-11-23: the clipboard's text, 4,000 characters of it,
		whoever had copied it. A script reads it - app.kesClipboardText, ScriptReadText - so the tool's was a second way to
		the same text, and the one that handed a person's copy in another program to the client. It went; Run says where.) */

	/** Puts TEXT on the clipboard (2026-10-28), for a test that pastes - owned by nobody once done (the window that set it
		is destroyed), so no program of the test's stands as an owner that may stop answering: PowerShell's Set-Clipboard
		leaves its process as the owner, and the first day's hang was InDesign emptying the clipboard of such an owner.
		REFUSED WHILE NOTHING IS SAVED - this tool never loses the person's clipboard by itself. The answer gives the
		length, not the text. */
	const char* const kNotSavedYet = "NOT SET: nothing is saved, and the clipboard now is the person's - clipboard "
									 "action=save first (restore puts theirs back after). Nothing was changed.";

	bool SetText(const std::string& utf8, std::string& out)
	{
		if (gStack.empty())
		{
			out = kNotSavedYet;
			return false;
		}
		std::string why;
		if (!OwnerAnswers(why))
		{
			out = "NOT SET: " + why + " - emptying the clipboard would wait on it. Nothing was changed.";
			return false;
		}
		const std::wstring text = Wide(utf8);
		HGLOBAL g = ::GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
		wchar_t* p = (g != nil) ? static_cast<wchar_t*>(::GlobalLock(g)) : nil;
		if (p == nil)
		{
			if (g != nil)
				::GlobalFree(g);
			out = "no memory for the text - nothing was changed";
			return false;
		}
		if (!text.empty())
			::memcpy(p, text.data(), text.size() * sizeof(wchar_t));
		p[text.size()] = 0;
		::GlobalUnlock(g);
		const HWND owner = MakeOwner();
		if (owner == nil)
		{
			::GlobalFree(g);
			out = "no window could be made to own the clipboard - nothing was changed";
			return false;
		}
		if (!Open(owner))
		{
			::GlobalFree(g);
			::DestroyWindow(owner);
			out = "the clipboard is held open by another program - nothing was changed; try again";
			return false;
		}
		::EmptyClipboard();
		const bool set = (::SetClipboardData(CF_UNICODETEXT, g) != nil);
		if (!set)
			::GlobalFree(g);		// still ours: the clipboard did not take it
		::CloseClipboard();
		::DestroyWindow(owner);
		gPutSequence = set ? ::GetClipboardSequenceNumber() : 0;
		std::ostringstream o;
		if (set)
			o << "set " << text.size() << " character(s) of text, owned by nobody. " << gStack.size()
			  << " saved - restore puts the newest back.";
		else
			o << "NOT SET: Windows refused the text - the clipboard is now EMPTY. " << gStack.size()
			  << " saved - restore puts the newest back.";
		out = o.str();
		return set;
	}
}

bool KIDMCPClipboard::DoorMayHaveText()
{
	return TextIsOurs();
}

bool KIDMCPClipboard::ScriptReadText(std::string& outUtf8, bool& outHadText, std::string& why)
{
	outUtf8.clear();
	outHadText = false;
	if (!OwnerAnswers(why))
	{
		why += " - nothing was read";
		return false;
	}
	if (!Open(nil))
	{
		why = "the clipboard is held open by another program - nothing was read; try again";
		return false;
	}
	const HANDLE h = ::IsClipboardFormatAvailable(CF_UNICODETEXT) ? ::GetClipboardData(CF_UNICODETEXT) : nil;
	std::wstring text;
	if (h != nil)
	{
		const wchar_t* p = static_cast<const wchar_t*>(::GlobalLock(h));
		if (p != nil)
		{
			const size_t most = ::GlobalSize(h) / sizeof(wchar_t);
			size_t n = 0;
			while (n < most && p[n] != 0)
				++n;
			text.assign(p, n);
			::GlobalUnlock(h);
			outHadText = true;
		}
	}
	::CloseClipboard();
	if (outHadText)
		outUtf8 = Utf8(text.c_str());
	return true;
}


bool KIDMCPClipboard::ScriptSetText(const std::string& utf8, std::string& why)
{
	if (!OwnerAnswers(why))
	{
		why += " - emptying the clipboard would wait on it, so nothing was changed";
		return false;
	}
	const std::wstring text = Wide(utf8);
	HGLOBAL g = ::GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
	wchar_t* p = (g != nil) ? static_cast<wchar_t*>(::GlobalLock(g)) : nil;
	if (p == nil)
	{
		if (g != nil)
			::GlobalFree(g);
		why = "no memory for the text - nothing was changed";
		return false;
	}
	if (!text.empty())
		::memcpy(p, text.data(), text.size() * sizeof(wchar_t));
	p[text.size()] = 0;
	::GlobalUnlock(g);
	// A WINDOW TO OWN IT FOR THE MOMENT: with no window, EmptyClipboard leaves no owner and SetClipboardData fails. Destroyed
	//  at once after (MakeOwner's own reason): owned by nobody, the text stays - it is rendered already, not on demand.
	const HWND owner = MakeOwner();
	if (owner == nil)
	{
		::GlobalFree(g);
		why = "no window could be made to own the clipboard - nothing was changed";
		return false;
	}
	if (!Open(owner))
	{
		::GlobalFree(g);
		::DestroyWindow(owner);
		why = "the clipboard is held open by another program - nothing was changed; try again";
		return false;
	}
	::EmptyClipboard();
	const bool set = (::SetClipboardData(CF_UNICODETEXT, g) != nil);
	if (!set)
		::GlobalFree(g);		// still ours: the clipboard did not take it
	::CloseClipboard();
	::DestroyWindow(owner);
	gPutSequence = set ? ::GetClipboardSequenceNumber() : 0;
	if (!set)
		why = "Windows refused the text - the clipboard is now EMPTY";
	return set;
}


bool KIDMCPClipboard::Run(const std::string& action, const std::string* text, std::string& out)
{
	// text belongs to set_text alone, and set_text needs it - refused rather than ignored either way.
	if ((text != nil) != (action == "set_text"))
	{
		out = text != nil ? "text is for action=set_text only - nothing was done"
						  : "set_text needs text (the text to put on the clipboard) - nothing was done";
		return false;
	}
	if (action == "status" || action.empty())
		return Status(out);
	if (action == "read_text")
	{
		// (2026-11-23) Retired: one way to the clipboard's text, and it is the script's.
		out = "read_text is retired - a script reads the clipboard's text: app.kesClipboardText (read_python script='app.kesClipboardText'). "
			  "Inside a call of this server's it reads a text InDesign copied or this server put there, not one copied in another program.";
		return false;
	}
	if (action == "set_text")
		return SetText(*text, out);
	if (action == "save")
		return Save(out);
	if (action == "restore")
		return Restore(out);
	if (action == "forget")
	{
		const bool had = !gStack.empty();
		if (had)
			gStack.pop_back();
		out = had ? "the newest saved clipboard was dropped, not put back - " + std::to_string(gStack.size()) + " saved now"
				  : "nothing was saved";
		return true;
	}
	out = "clipboard's action is status (default), peek, set_text, save, restore or forget";
	return false;
}

KIDMCPClipboard::Route KIDMCPClipboard::Plan(const std::string& action, const std::string* text, const std::string* from,
											 std::string& out)
{
	if (from != nil && action != "set_text")
	{
		out = "from is for action=set_text only - nothing was done";
		return kRefused;
	}
	if (from != nil && *from != "indesign" && *from != "another_app")
	{
		out = "from is indesign (the default - InDesign's own copy) or another_app (owned by nobody) - nothing was done";
		return kRefused;
	}
	const bool inDesign = (action == "peek") || (action == "set_text" && (from == nil || *from == "indesign"));
	if (!inDesign)
		return kHere;		// Run checks its own arguments
	if (action == "peek" && text != nil)
	{
		out = "text is for action=set_text only - nothing was done";
		return kRefused;
	}
	if (action == "set_text" && text == nil)
	{
		out = "set_text needs text (the text to put on the clipboard) - nothing was done";
		return kRefused;
	}
	if (action == "set_text" && gStack.empty())
	{
		out = kNotSavedYet;
		return kRefused;
	}
	std::string why;
	if (!OwnerAnswers(why))
	{
		out = (action == "peek") ? "NOT PEEKED: " + why + " - InDesign's main thread would wait on it. Nothing was read."
								 : "NOT SET: " + why + " - emptying the clipboard would wait on it. Nothing was changed.";
		return kRefused;
	}
	return kMainThread;
}

std::string KIDMCPClipboard::AfterMainThread(const std::string& action, const std::string& answer)
{
	if (action != "set_text")
		return answer;
	return answer + " " + std::to_string(gStack.size()) + " saved - restore puts the newest back.";
}

void KIDMCPClipboard::Shutdown()
{
	std::vector<Kept>().swap(gStack);
}

// End, KIDMCPClipboard.cpp.
