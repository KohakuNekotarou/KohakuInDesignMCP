//========================================================================================
//
//  KIDMCPWebP.h
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - pixels to a WebP file's bytes and back, by libwebp (2026-11-10).
//
//  THE ONE PLACE libwebp IS CALLED. Two things are encoded as WebP - what kesExportWebP writes to a file
//  (KIDMCPImageExport) and a picture capture sends when format=webp is asked (KIDMCPCapture, KIDMCPSnapshot) - and one is
//  decoded: a WebP that capture has just made, when count= or colors= is to read it (GDI+ reads no WebP).
//
//  libwebp 1.6.0 is in third_party/libwebp-1.6.0 (BSD; VERSION.txt there says what was taken), built as
//  KIDMCPLibWebP.lib and linked into this plug-in. Its encoder writes no colour profile and no resolution.
//
//  WHAT IT NAMES: nothing of InDesign's and nothing of Windows' - numbers in, bytes out - so any thread may call it.
//
//========================================================================================

#ifndef __KIDMCPWebP_h__
#define __KIDMCPWebP_h__

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

struct WebPAnimEncoder;		// libwebp's (src/webp/mux.h)

namespace KIDMCPWebP
{
	/** The longest side a WebP holds - the format's own limit. */
	const int kMostSide = 16383;

	/** Encodes a picture as a WebP file's bytes.
		@param alpha IN whether the pixels' alpha is kept. False: every pixel is opaque, whatever fillRow left in its top byte.
		@param lossless IN the very pixels; false is the lossy coding, at quality.
		@param quality IN 0 to 100. Lossy: how close to the picture. Lossless: how hard libwebp works for a smaller file
			   (75, its own default, is what a picture sent by capture is encoded at).
		@param fillRow IN called once for each row, top to bottom, with `width` pixels to write: 0xAARRGGBB, the colour NOT
			   multiplied by the alpha. It writes into libwebp's own buffer, so no second copy of the picture is made.
		@param out OUT the file's bytes.
		@return false, with why, when a side is over kMostSide, there is no memory for it, or libwebp fails. */
	bool Encode(int width, int height, bool alpha, bool lossless, float quality,
				const std::function<void(int y, uint32_t* row)>& fillRow, std::vector<unsigned char>& out, std::string& why);

	/** Whether these bytes begin as a WebP file does ("RIFF", a size, "WEBP"). */
	bool IsWebP(const unsigned char* bytes, size_t count);

	/** A WebP file's bytes back into pixels: 4 bytes each - B, G, R, A - top-down, the colour not multiplied by the alpha.
		@return false when libwebp does not read them. */
	bool Decode(const unsigned char* bytes, size_t count, int& width, int& height, std::vector<unsigned char>& bgra);

	/** An animated WebP made frame by frame (libwebp's WebPAnimEncoder): Begin, Add for every frame, End for the file's
		bytes. Every frame is of the size Begin was given, and opaque. An animation let go of without End is dropped. */
	class Animation
	{
	public:
		Animation();
		~Animation();

		/** @param loops IN how many times it plays; 0: for ever.
			@return false, with why, when a side is over kMostSide or libwebp cannot begin. One going already is dropped. */
		bool Begin(int width, int height, bool lossless, float quality, int loops, std::string& why);

		/** One frame, shown for `milliseconds` (1 at the least). fillRow as Encode's: 0xAARRGGBB a pixel, the alpha not read. */
		bool Add(int milliseconds, const std::function<void(int y, uint32_t* row)>& fillRow, std::string& why);

		/** The file's bytes, and the animation is over - whether it answers true or false (no frame, libwebp fails). */
		bool End(std::vector<unsigned char>& out, std::string& why);

		/** Lets go of what was begun: nothing is written. */
		void Drop();

		bool Going() const { return fEncoder != nullptr; }
		int Width() const { return fWidth; }
		int Height() const { return fHeight; }
		int Frames() const { return fFrames; }
		int Milliseconds() const { return fAt; }

	private:
		Animation(const Animation&);				// (one encoder, one owner)
		Animation& operator=(const Animation&);

		WebPAnimEncoder*	fEncoder;
		int					fWidth, fHeight, fFrames, fAt;		///< fAt: when the next frame begins, in milliseconds
		bool				fLossless;
		float				fQuality;
	};
}

#endif // __KIDMCPWebP_h__
