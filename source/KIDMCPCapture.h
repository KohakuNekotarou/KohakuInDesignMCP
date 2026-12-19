//========================================================================================
//
//  KIDMCPCapture.h
//
//  A picture of what is on the screen, as PNG bytes, base64 for JSON.
//
//  WHY THIS IS THE ONE TOOL THAT COULD NOT BE ANYTHING ELSE
//
//  Everything else Kohaku MCP for Adobe InDesign does over MCP could be done without MCP. A shell command can
//  open the pipe; COM's DoScript can run a script and print what it returns; either way the
//  answer arrives as text and text is what a terminal carries. Measured 2026-08-24: the console
//  inside InDesign reaches InDesign through plain COM with no server in between.
//
//  An image is the exception, and the exception is narrow and checkable. Content reaches a model
//  either as an image content block in a tool result, or as a file read off disk. A relay's
//  stdout is neither: base64 printed as text is a long string and stays a long string - nothing
//  turns it back into pixels on the way in. So "show me what the user is looking at" without
//  leaving a file behind has exactly one route, and this file is the InDesign end of it.
//
//  A HASH, AN ID, OR ANY OTHER SHORT STAND-IN DOES NOT HELP. There is no store on the far side
//  to resolve one against; whatever scheme is used, the bytes still have to cross. The only
//  thing a two-step scheme changes is how many round trips it takes to send them.
//
//  A DIALOG ON SCREEN DOES NOT PUT THIS OUT OF REACH - corrected 2026-08-25, having been asserted
//  here for a day without being tried. With InDesign's About box standing open from the Help menu,
//  both captures were taken normally: a modal raised by the USER INTERFACE does not block the call
//  that carries the request (see KIDMCPMcp.h for the measurement). Only a modal raised inside one of
//  our own calls blocks that call.
//
//  AND THE DIALOG ITSELF IS NO LONGER MISSING (2026-08-26). It used to be: "app" is the main
//  window and a dialog is a separate top-level window, so it was simply not in the picture, while
//  "screen" catches whatever is frontmost - during a test as likely to be somebody's terminal.
//  target="dialog", and a handle from the list_modal_dialogs tool, photograph one on purpose. That mattered
//  more than tidiness: a dialog's BUTTONS cannot be read by any other means, because InDesign
//  draws them itself and they own no windows, so the picture is the only way to find out what the
//  choices are and press one (KIDMCPDismiss.h). Its TEXT was always readable without any of this -
//  the hidden Edit child of a #32770 answers WM_GETTEXT with the whole message.
//
//  WHAT IT NAMES
//
//  Nothing of InDesign's. No PMString, no interface, no boss - only Win32, GDI+ and std::string,
//  the same boundary the pipe thread keeps for the same reason: it makes the set of things this
//  code could possibly disturb small enough to state.
//
//========================================================================================

#ifndef __KIDMCPCapture_h__
#define __KIDMCPCapture_h__

#include <functional>
#include <string>
#include <vector>

/** Screen capture. Free functions: there is one screen and one application window, and what the
	rest of the plug-in needs is a picture of one of them.
*/
namespace KIDMCPCapture
{
	struct Crop;
	struct Bits;

	/** The file a picture is sent as. */
	enum Format { kPNG = 0, kWebP = 1 };

	/** WHILE ONE STANDS, THE PICTURES THIS THREAD ENCODES ARE OF ITS FORMAT (2026-11-10, capture format=webp): Encode's - so
		CaptureRegion's and FilmPicture's - and KIDMCPSnapshot::Render's. With none standing they are PNG.
		A WebP is lossless: the pixels a PNG would hold, in half the bytes or fewer - so a big picture meets the transfer
		budget with fewer shrinks. Measured 2026-11-10 (suite capture), in base64 characters: the main window, 1382x744, in
		colour 14,720 against a PNG's 47,668 - whole under a budget of 30,000, where the PNG was shrunk to 423x228 in four
		passes - and in grey 13,184 against 27,128; an A4 page with one square drawn at 72 dpi, 268 against 4,424.
		Encoding it takes 20 to 50 ms longer than a PNG for a window or the screen (measured on whole calls; libwebp's own
		defaults, method 4, at quality 75 - on a window the hardest setting gained 3% for thirty times the time).
		WHY A STANDING CHOICE AND NOT AN ARGUMENT: capture reaches Encode through a dozen doors (a window, a watch and its
		 film, labels, a glance and its detail, a panel, a drawn page) on two threads. The format is one choice of the call,
		 made once where the call arrives; a door written later is covered without knowing of it. What a picture IS is then
		 read off its own bytes (MimeTypeOf), never off what was asked.
		OF THE THREAD IT STANDS ON: a picture another thread encodes meanwhile is that thread's own.
		A picture a WebP cannot hold (a side over 16,383 pixels) is encoded as a PNG, and its bytes say so. */
	class EncodeAs
	{
	public:
		explicit EncodeAs(Format format);
		~EncodeAs();
	private:
		Format fBefore;
		EncodeAs(const EncodeAs&);
		EncodeAs& operator=(const EncodeAs&);
	};

	/** The format a picture encoded on this thread now is of. */
	Format EncodingAs();

	/** "image/webp", "image/jpeg" or "image/png": what a picture IS, read off the first bytes of its base64 - the name an
		answer gives it. A client decodes by the name, so the name is taken from the bytes and cannot disagree with them
		(a WebP called image/png is a picture nobody can open). */
	const char* MimeTypeOf(const std::string& imageBase64);

	/** ", as a lossless WebP" for a WebP and nothing for a PNG - what a note says after a picture's size. */
	const char* FormatWords(const std::string& imageBase64);

	/** Takes one picture - of a whole window, or a part of it cut out and enlarged (capture's screen_rect and scale,
		2026-10-11).

		@param target IN "app" for InDesign's own main window, "dialog" for the frontmost dialog, or a handle from the
		       list_modal_dialogs tool ("0x507ae"). ("screen", the whole desktop, is refused since 2026-11-24.)
		       THE LAST TWO EXIST BECAUSE A DIALOG'S BUTTONS CANNOT BE READ ANY OTHER WAY:
		       InDesign draws them itself, so they own no windows and no Win32 call will name
		       them. Photographing the dialog is the only way to learn what the choices are, and
		       therefore the only way to press one on purpose (KIDMCPDismiss.h).
		       THE TWO ARE NOT THE SAME PICTURE and the difference is not cosmetic: floating
		       panels are separate top-level windows, so they do NOT appear in a capture of the
		       main window (measured for another plug-in). "app" is the
		       document and the docked panels; a floating panel is photographed by its own handle.
		@param crop IN SCREEN pixels, as Grab takes it; fValid=false = the whole window.
		WHY a crop and an enlargement: a plug-in's own tree rows and labels draw their text themselves, so inspect_ui
		 reads no label for them, and a picture of a whole window shows that text at its real size - another plug-in's change rows
		 had to be cut out and enlarged by hand to be read (2026-10-11, one word was misread from the full picture first).
		@param scale IN 1 to 4: each pixel becomes a scale x scale block before encoding - no smoothing, which would
		       invent the grey edges small text is hard to read through.
		@param maxPixels IN longest edge of the result. A larger picture is scaled down to it.
		    maxPixels IS IGNORED FOR A DIALOG, deliberately. The coordinates read off the picture are
		    what answer_modal_dialog is given, and it measures from the window's own top-left; scaling would move
		    every button without saying so.
		@param gray IN encode as 8-bit greyscale. HALF THE BYTES, MEASURED: a 1382x744 window
		       is 41,091 in colour and 20,746 in grey.
		       AND THE FIRST ATTEMPT AT THIS SAVED NOTHING. Setting R=G=B and encoding as usual
		       came out 44,386 against 44,117 - very slightly LARGER. The saving is not in the
		       values but in the CHANNEL COUNT, so the image has to really be one byte per pixel
		       (MakeGray8 in the .cpp). A plausible idea, measured, and wrong.
		       ALSO MEASURED: once grey, lowering maxPixels barely helps - 20,746 to 19,852 at
		       half the width - because downscaling invents grey levels as fast as it removes
		       pixels. Grey first, smaller second.
		@param maxBytes IN a ceiling on the base64 the answer may carry, or 0 for none. A picture
		       that comes out bigger is RE-ENCODED SMALLER until it fits, and the note says so.
		       WHY A CEILING EXISTS AT ALL: a reply too large for the client is delivered as a
		       closed socket, which is indistinguishable from the server having crashed - so
		       the failure that needed diagnosing looked exactly like the failure it was
		       supposed to help diagnose. IGNORED FOR A DIALOG, like maxPixels and for the same
		       reason: those coordinates are used.
		@param pngBase64 OUT the PNG, base64-encoded, ready to be a JSON string.
		@param note OUT what was captured: which window, its class and title, the size before and
		       after scaling, and the byte count - and, when a crop or an enlargement was given, how a point
		       read off the picture maps back to the screen. THIS IS NOT DECORATION. The main window is
		       found by a heuristic (below), so the answer has to say what it picked - a heuristic
		       that guesses wrong and says nothing produces a confident picture of the wrong thing.
		@return true if pngBase64 holds an image; false if it does not, and note says why.
		(A `baseline` - a picture kept by name and compared with the next under that name - was an argument until
		 2026-10-13: unused for a month, it went in the tidy-up.)
		@param grabbed OUT, when given: the pixels photographed, before any enlarging or budget - capture read_text
			   reads its words from these (KIDMCPOcr), so the text and the picture are one grab, not two moments.
		@param drawOn IN, when given: called with the picture after it is enlarged and before it is encoded, and the scale - capture
			   labels= puts its numbers there (2026-10-31), so they stay sharp and `grabbed` stays clean. */
	bool CaptureRegion(const std::string& target, const Crop& crop, int scale, int maxPixels, bool gray,
					   int maxBytes, std::string& pngBase64, std::string& note, Bits* grabbed = nullptr,
					   const std::function<void(Bits&, int)>& drawOn = std::function<void(Bits&, int)>());

	// ---- the same picture in three steps, for a caller who needs to look between them ----------
	//
	// WHY THE STEPS ARE PUBLISHED. `mark add capture:true` (KIDMCPMarkWhere / KIDMCPMarkTool)
	// wants a picture of the part of the layout window a mark landed in, and it wants to KNOW
	// whether the mark is in the picture - not to assume it. That is two grabs of the same rectangle,
	// one before the mark is drawn and one after, a count of the pixels that differ, and ONE
	// encoding. CaptureRegion() does grab-compare-encode as a unit and cannot be asked for the middle,
	// so the unit is split here and CaptureRegion() is written on top of the pieces - one PrintWindow,
	// one encoder, one budget loop, whichever door was used.
	//
	// STILL NOTHING OF INDESIGN'S. The rectangle arrives as SCREEN PIXELS, which is a Win32 idea;
	// turning a page position into one is the caller's business and stays on the caller's side of
	// this boundary (KIDMCPMarkWhere).

	/** A rectangle in SCREEN pixels, right and bottom exclusive. fValid=false means "the whole window". */
	struct Crop
	{
		bool	fValid;
		int		fLeft, fTop, fRight, fBottom;
		/** (2026-12-02) The cut is the front layout view (capture target=view): a window of InDesign's standing over it is left out
			by design, and the words under the picture say so instead of pointing at target app. */
		bool	fViewAlone;
		Crop() : fValid(false), fLeft(0), fTop(0), fRight(0), fBottom(0), fViewAlone(false) {}
	};

	/** What a grab produced: 32bpp top-down rows, fWidth*4 bytes each, the fourth byte padding. */
	struct Bits
	{
		std::vector<unsigned char>	fBits;
		int							fWidth;
		int							fHeight;
		/** Which window, class, title and size - the same words CaptureRegion() puts after "captured". */
		std::string					fSubject;
		/** true when the target named one window by handle or as the dialog: CaptureRegion() then
			neither scales nor budgets it, because coordinates are read off that picture. */
		bool						fNamedWindow;
		/** Where the top-left pixel of these bits was on the SCREEN (2026-10-11) - the window's corner, or the
			crop's after trimming. What CaptureRegion maps a point read off the picture back to. */
		int							fScreenLeft;
		int							fScreenTop;
		/** The window photographed - an HWND, kept as void* because this header does not include windows.h - or null
			for the screen (2026-10-25: a press on a point read off this picture asks, right before it goes, whether
			that window still owns the point - KIDMCPMcp's PointStillOwned). */
		void*						fWindow;
		// (fScreenCopy and fForeign - a window copied off the screen, and whose pixels stood in front of it - went with the screen
		//  copy itself, 2026-11-24: every picture is now a window drawing itself.)
		Bits() : fWidth(0), fHeight(0), fNamedWindow(false), fScreenLeft(0), fScreenTop(0), fWindow(nullptr) {}
	};

	/** Step one: photographs the target (as Capture's `target`; "screen" is refused - the screen is never copied, 2026-11-24)
		and cuts `crop` out of it when valid. A crop that misses the window entirely is a
		refusal with a note, not an empty picture; one that overlaps it partly is trimmed and the note
		says by how much. @return true when out holds pixels. */
	bool Grab(const std::string& target, const Crop& crop, Bits& out, std::string& note);

	/** (2026-12-13) The part of a rectangle on the SCREEN that no monitor shows, in words ("12% of it is on no monitor - 212 px
		past the bottom edge (y 1040)") - "" when all of it is on one. Windows has nothing to draw there, so a window's picture is
		BLACK where it stands off the screen, and a person cannot see that part either (measured 2026-12-13: a window made 1000x788
		ran past the bottom, and its lower band was photographed four ways before the black was understood).
		@param window IN the window the rectangle is of, or null: only its visible frame counts (Windows 10 keeps an invisible
		       border round a window, which may stand off the screen), and a maximised window, whose frame overhangs its monitor
		       by design, is never off it. */
	std::string OffScreenWords(int left, int top, int right, int bottom, void* window);

	/** (2026-12-13) The line a picture of a window carries when part of it stood off the screen (OffScreenWords) - "" otherwise,
		and for bits that are no window's (a page drawn from the document). One wording for capture and its glance. */
	std::string OffScreenLine(const Bits& bits);

	/** Step three: scales to maxPixels, greys, encodes as PNG within maxBytes (0 = no budget) -
		exactly Capture's own loop - and writes the "captured at WxH, sent at WxH (N base64 chars)"
		line and the shrink notice into `note`. @return true when pngBase64 holds an image.
		@param greyLevels IN with gray: 2 to 255 puts the greys on that many even steps - half the bytes at 16, the words as
			   legible (capture glance=true, 2026-11-09, KIDMCPGlance.h); 0 keeps all 256. */
	bool Encode(const Bits& bits, int maxPixels, bool gray, int maxBytes,
				std::string& pngBase64, std::string& note, int* sentWidth = nullptr, int greyLevels = 0);

	/** Step two, when wanted: how many pixels of `now` differ from `before` on the three colour
		channels, and the rectangle they fall in (inclusive; left>right when none differ).
		@return the count, or -1 when the two are not the same size and cannot be compared. */
	long DifferingPixels(const Bits& before, const Bits& now, int& left, int& top, int& right, int& bottom);

	/** A watch's moments, kept for FilmPicture (capture frames=, 2026-10-31). WHY: a watch said when pixels changed and sent the last
		picture, so what stood there for 200 ms was named and never seen - the ripple's frames were cut out of a recording
		the same evening. FULL PICTURES, a main window's about 4 MB each: fWanted is at most 16, and when it is reached every other
		one goes. */
	struct Film
	{
		int					fWanted;
		std::vector<Bits>	fFrames;		///< the first is the picture the watch began from
		std::vector<long>	fAt;			///< ms from the start of the watch
		std::vector<long>	fPixels;		///< how many pixels changed
		bool				fThinned;		///< frames were let go to stay within fWanted
		bool				fHasBox;		///< fLeft.. hold what changed - false when nothing did, or the window changed size
		int					fLeft, fTop, fRight, fBottom;	///< SCREEN pixels, right and bottom exclusive
		size_t				fChanges;		///< the changes seen, kept or not
		explicit Film(int wanted = 0) : fWanted(wanted), fThinned(false), fHasBox(false), fLeft(0), fTop(0), fRight(0), fBottom(0), fChanges(0) {}
	};

	/** THE EYE OVER TIME (2026-10-31: every look was one picture, so when a thing changed could only be guessed - the Query menu's
		flicker of another plug-in's picks was measured by hand). Photographs `target` every everyMs for watchMs (settleMs > 0: stops once
		nothing has changed for that long) against ioLast, and says when pixels changed and where. On a worker: a picture takes
		tens of ms, and the wait is the whole call. No picture of its own is sent: ioLast is the last one taken.
		A CARET IS NOT A CHANGE: the same box the shape of a text caret changing again is its blink (KIDMCPSee::CaretShaped) - it is
		 counted apart, and settleMs does not wait for it. A window with a focused field never settled before.
		@param ioLast IN the picture to compare the first with, OUT the last that differed.
		@param film IN OUT, when given: keeps the moments, for FilmPicture.
		@return the answer's words. */
	std::string WatchFrom(const std::string& target, const Crop& crop, int watchMs, int everyMs, int settleMs, Bits& ioLast, Film* film = nullptr);

	/** A film's moments side by side in one picture, numbered, cut to what changed with room round it, enlarged when that is small.
		@param words OUT what each number is - or why there is no picture.
		@return true when pngBase64 holds the picture. */
	bool FilmPicture(const Film& film, int maxPixels, bool gray, int maxBytes, std::string& pngBase64, std::string& words);

	/** capture compare=true (2026-10-28 - another plug-in's canvas run of 10-25 compared two pictures pixel by pixel in
		PowerShell): `now` against the last picture taken of the same `key`
		(the target and the cut, as the caller spells them), kept here - three keys at most, the oldest dropped. Any
		thread (a lock). @return the sentence for the answer - CHANGED with the count and the box in SCREEN pixels,
		UNCHANGED, or why nothing was compared; `now` is kept for the next call either way. */
	std::string CompareWithLast(const std::string& key, const Bits& now);

	/** RFC 4648 base64, for whatever else has PNG bytes to send.

		PUBLISHED RATHER THAN COPIED. KIDMCPSnapshot renders pages through InDesign's own rasteriser
		and arrives at exactly the same problem this file already solved - bytes that have to
		travel as a JSON string. A second encoder would be a second place to get the padding
		wrong, and it would be wrong only for inputs whose length happens to be the awkward one.
		@param bytes IN the raw data.
		@return the encoded text, without line breaks.
	*/
	std::string Base64Of(const std::string& bytes);

	/** A picture as base64 - what KIDMCPSnapshot hands back for a page, spread, item or PDF page drawn by InDesign (PNG or
		JPEG) - back into pixels, in Bits' layout (32bpp B, G, R, padding; top-down). fScreenLeft / fScreenTop stay 0: a
		drawn picture is on no screen.
		WHY (2026-10-30): capture count= counts the pixels of a DRAWN picture through this - the picture the answer
		 sends, decoded once - while a window's are counted from the grab itself.
		@return false, with why, when the text is not base64 or GDI+ cannot read it. */
	bool BitsFromImageBase64(const std::string& base64, Bits& out, std::string& why);
}

#endif // __KIDMCPCapture_h__
