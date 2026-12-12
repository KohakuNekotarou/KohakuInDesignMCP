//========================================================================================
//
//  KIDMCPWebP.cpp - pixels to a WebP file's bytes and back, by libwebp: see KIDMCPWebP.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "../third_party/libwebp-1.6.0/src/webp/decode.h"	// libwebp (BSD; third_party/libwebp-1.6.0/VERSION.txt) - KIDMCPLibWebP.lib
#include "../third_party/libwebp-1.6.0/src/webp/encode.h"
#include "../third_party/libwebp-1.6.0/src/webp/mux.h"		// WebPAnimEncoder - an animated WebP

#include "KIDMCPWebP.h"

#include <cstdio>
#include <cstring>
#include <new>		// std::bad_alloc - a picture whose pixels do not fit in memory (Decode)

bool KIDMCPWebP::Encode(int width, int height, bool alpha, bool lossless, float quality,
						const std::function<void(int y, uint32_t* row)>& fillRow, std::vector<unsigned char>& out, std::string& why)
{
	out.clear();
	if (width <= 0 || height <= 0 || !fillRow)
	{
		why = "there are no pixels to encode";
		return false;
	}
	if (width > kMostSide || height > kMostSide)
	{
		why = "a WebP holds a side of 16383 pixels at the most";
		return false;
	}
	WebPConfig config;
	WebPPicture picture;
	if (!::WebPConfigInit(&config) || !::WebPPictureInit(&picture))
	{
		why = "libwebp could not be set up (its version and this plug-in's do not agree)";
		return false;
	}
	config.lossless = lossless ? 1 : 0;
	config.quality = quality;
	config.exact = 1;						// the colour under a clear pixel is kept as it was given
	if (!::WebPValidateConfig(&config))
	{
		why = "the quality is not one a WebP is encoded at (0 to 100)";
		return false;
	}
	picture.use_argb = 1;
	picture.width = width;
	picture.height = height;
	if (!::WebPPictureAlloc(&picture))
	{
		why = "no memory to encode the picture";
		return false;
	}
	for (int y = 0; y < height; ++y)
	{
		uint32_t* const row = picture.argb + static_cast<size_t>(y) * static_cast<size_t>(picture.argb_stride);
		fillRow(y, row);
		if (!alpha)
			for (int x = 0; x < width; ++x)
				row[x] |= 0xFF000000u;
	}
	WebPMemoryWriter writer;
	::WebPMemoryWriterInit(&writer);
	picture.writer = ::WebPMemoryWrite;
	picture.custom_ptr = &writer;
	const int encoded = ::WebPEncode(&config, &picture);
	const int code = static_cast<int>(picture.error_code);
	::WebPPictureFree(&picture);
	const bool ok = encoded && writer.mem != nullptr && writer.size > 0;
	if (ok)
		out.assign(writer.mem, writer.mem + writer.size);
	else
	{
		char text[120] = { 0 };
		std::snprintf(text, sizeof(text), "libwebp could not encode the picture (its error %d)", code);
		why = text;
	}
	::WebPMemoryWriterClear(&writer);
	return ok;
}

KIDMCPWebP::Animation::Animation()
	: fEncoder(nullptr)
	, fWidth(0)
	, fHeight(0)
	, fFrames(0)
	, fAt(0)
	, fLossless(false)
	, fQuality(75.0f)
{
}

KIDMCPWebP::Animation::~Animation()
{
	Drop();
}

void KIDMCPWebP::Animation::Drop()
{
	if (fEncoder != nullptr)
		::WebPAnimEncoderDelete(fEncoder);
	fEncoder = nullptr;
	fWidth = fHeight = fFrames = fAt = 0;
}

bool KIDMCPWebP::Animation::Begin(int width, int height, bool lossless, float quality, int loops, std::string& why)
{
	Drop();
	if (width <= 0 || height <= 0)
	{
		why = "there are no pixels to encode";
		return false;
	}
	if (width > kMostSide || height > kMostSide)
	{
		why = "a WebP holds a side of 16383 pixels at the most";
		return false;
	}
	WebPAnimEncoderOptions options;
	WebPConfig config;
	if (!::WebPAnimEncoderOptionsInit(&options) || !::WebPConfigInit(&config))
	{
		why = "libwebp could not be set up (its version and this plug-in's do not agree)";
		return false;
	}
	config.lossless = lossless ? 1 : 0;
	config.quality = quality;
	if (!::WebPValidateConfig(&config))
	{
		why = "the quality is not one a WebP is encoded at (0 to 100)";
		return false;
	}
	options.anim_params.loop_count = (loops > 0) ? loops : 0;
	fEncoder = ::WebPAnimEncoderNew(width, height, &options);
	if (fEncoder == nullptr)
	{
		why = "no memory to begin the animation";
		return false;
	}
	fWidth = width;
	fHeight = height;
	fLossless = lossless;
	fQuality = quality;
	return true;
}

bool KIDMCPWebP::Animation::Add(int milliseconds, const std::function<void(int y, uint32_t* row)>& fillRow, std::string& why)
{
	if (fEncoder == nullptr || !fillRow)
	{
		why = "no animation was begun";
		return false;
	}
	WebPConfig config;
	WebPPicture picture;
	if (!::WebPConfigInit(&config) || !::WebPPictureInit(&picture))
	{
		why = "libwebp could not be set up (its version and this plug-in's do not agree)";
		return false;
	}
	config.lossless = fLossless ? 1 : 0;
	config.quality = fQuality;
	picture.use_argb = 1;
	picture.width = fWidth;
	picture.height = fHeight;
	if (!::WebPPictureAlloc(&picture))
	{
		why = "no memory for the frame";
		return false;
	}
	for (int y = 0; y < fHeight; ++y)
	{
		uint32_t* const row = picture.argb + static_cast<size_t>(y) * static_cast<size_t>(picture.argb_stride);
		fillRow(y, row);
		for (int x = 0; x < fWidth; ++x)
			row[x] |= 0xFF000000u;
	}
	const int added = ::WebPAnimEncoderAdd(fEncoder, &picture, fAt, &config);
	::WebPPictureFree(&picture);
	if (!added)
	{
		const char* const said = ::WebPAnimEncoderGetError(fEncoder);
		why = std::string("libwebp could not take the frame") + ((said != nullptr && said[0] != 0) ? std::string(" (") + said + ")" : std::string());
		return false;
	}
	fAt += (milliseconds > 1) ? milliseconds : 1;
	++fFrames;
	return true;
}

bool KIDMCPWebP::Animation::End(std::vector<unsigned char>& out, std::string& why)
{
	out.clear();
	if (fEncoder == nullptr || fFrames == 0)
	{
		why = "the animation has no frame";
		Drop();
		return false;
	}
	// (a last call with no frame says when the last frame ends)
	WebPData data;
	::WebPDataInit(&data);
	const bool ok = ::WebPAnimEncoderAdd(fEncoder, nullptr, fAt, nullptr) != 0 && ::WebPAnimEncoderAssemble(fEncoder, &data) != 0
					&& data.bytes != nullptr && data.size > 0;
	if (ok)
		out.assign(data.bytes, data.bytes + data.size);
	else
	{
		const char* const said = ::WebPAnimEncoderGetError(fEncoder);
		why = std::string("libwebp could not put the animation together") + ((said != nullptr && said[0] != 0) ? std::string(" (") + said + ")" : std::string());
	}
	::WebPDataClear(&data);
	Drop();
	return ok;
}

bool KIDMCPWebP::IsWebP(const unsigned char* bytes, size_t count)
{
	return bytes != nullptr && count >= 12 && std::memcmp(bytes, "RIFF", 4) == 0 && std::memcmp(bytes + 8, "WEBP", 4) == 0;
}

bool KIDMCPWebP::Decode(const unsigned char* bytes, size_t count, int& width, int& height, std::vector<unsigned char>& bgra)
{
	width = 0;
	height = 0;
	bgra.clear();
	if (bytes == nullptr || !::WebPGetInfo(bytes, count, &width, &height) || width <= 0 || height <= 0)
		return false;
	// (the size is the file's own word - 16,383 a side is a gigabyte of pixels: one that does not fit is "could not be read")
	try
	{
		bgra.resize(static_cast<size_t>(width) * 4 * static_cast<size_t>(height));
	}
	catch (const std::bad_alloc&)
	{
		width = height = 0;
		return false;
	}
	if (::WebPDecodeBGRAInto(bytes, count, &bgra[0], bgra.size(), width * 4) == nullptr)
	{
		bgra.clear();
		return false;
	}
	return true;
}
