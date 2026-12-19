//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP)
//
//  How a mark of the client's moves (2026-11-02 - the client's marks, made to serve a video recording): mark add draw_ms draws it the way a hand would - a line or a frame grows along
//  its own path, a ring is drawn round a thing, a wash sweeps over the words like a highlighter, a caption is written a letter at
//  a time, and the badge and the label come once it is drawn; mark add seconds lets it fade and go by itself.
//
//  TIME, NOT FRAMES. A place of a mark holds the window of time it is drawn in (Window), and every draw - the mark tool's own
//   frames, a window InDesign repaints for its own reasons, a capture - works out how far it has got from the clock alone. So a
//   repaint that comes late shows the right moment, and nothing has to be told that a frame has passed.
//  EASED, as a hand moves: slow to start, slow to stop (Ease). A drawing of several strokes eases within each, as a hand lifts
//   between them.
//
//  Header-only and SDK-free: points are this file's own Pt (the adornments carry PMPoint across), and a test program
//  runs all of it outside InDesign.
//
//========================================================================================

#ifndef __KIDMCPMarkMotion_h__
#define __KIDMCPMarkMotion_h__

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace KIDMCPMarkMotion
{
	/** Milliseconds of a steady clock (KIDMCPMark::NowMs). */
	typedef unsigned long long Ms;

	struct Pt
	{
		double x, y;
		Pt() : x(0), y(0) {}
		Pt(double ax, double ay) : x(ax), y(ay) {}
	};

	/** When one place of a mark is drawn: from fFrom to fTo. fTo == 0 is no motion - drawn whole from the start. */
	struct Window
	{
		Ms fFrom, fTo;
		Window() : fFrom(0), fTo(0) {}
	};

	/** 0..1 to 0..1, slow at both ends (smoothstep); clamped outside. */
	inline double Ease(double t)
	{
		if (t <= 0.0)
			return 0.0;
		if (t >= 1.0)
			return 1.0;
		return t * t * (3.0 - 2.0 * t);
	}

	/** How much of a place is drawn at `now`: 1 with no motion or after its window, 0 before it, eased in it. */
	inline double Progress(const Window& w, Ms now)
	{
		if (w.fTo == 0 || now >= w.fTo)
			return 1.0;
		if (now <= w.fFrom || w.fTo <= w.fFrom)
			return 0.0;
		return Ease(static_cast<double>(now - w.fFrom) / static_cast<double>(w.fTo - w.fFrom));
	}

	inline double Length(const std::vector<Pt>& line)
	{
		double total = 0.0;
		for (size_t i = 1; i < line.size(); ++i)
			total += std::sqrt((line[i].x - line[i - 1].x) * (line[i].x - line[i - 1].x) + (line[i].y - line[i - 1].y) * (line[i].y - line[i - 1].y));
		return total;
	}

	/** The first `fraction` of a line by its length, its last point where the pen has got to. Empty at 0; the whole line at 1;
		a single point stays itself. */
	inline std::vector<Pt> Prefix(const std::vector<Pt>& line, double fraction)
	{
		std::vector<Pt> out;
		if (line.empty() || fraction <= 0.0)
			return out;
		if (fraction >= 1.0 || line.size() == 1)
			return line;
		const double want = Length(line) * fraction;
		double walked = 0.0;
		out.push_back(line[0]);
		for (size_t i = 1; i < line.size(); ++i)
		{
			const double dx = line[i].x - line[i - 1].x, dy = line[i].y - line[i - 1].y;
			const double step = std::sqrt(dx * dx + dy * dy);
			if (walked + step >= want)
			{
				const double t = (step > 0.0) ? (want - walked) / step : 1.0;
				out.push_back(Pt(line[i - 1].x + dx * t, line[i - 1].y + dy * t));
				return out;
			}
			walked += step;
			out.push_back(line[i]);
		}
		return out;
	}

	/** Places drawn one after another, each `weights[i]` long: how much of each is drawn when `fraction` of all is. */
	inline std::vector<double> Shares(const std::vector<double>& weights, double fraction)
	{
		double total = 0.0;
		for (size_t i = 0; i < weights.size(); ++i)
			total += (weights[i] > 0.0) ? weights[i] : 0.0;
		std::vector<double> out(weights.size(), 0.0);
		const double at = total * fraction;
		double before = 0.0;
		for (size_t i = 0; i < weights.size(); ++i)
		{
			const double w = (weights[i] > 0.0) ? weights[i] : 0.0;
			if (w <= 0.0)
				out[i] = (at >= before) ? 1.0 : 0.0;
			else
			{
				const double share = (at - before) / w;
				out[i] = (share <= 0.0) ? 0.0 : (share >= 1.0) ? 1.0 : share;
			}
			before += w;
		}
		return out;
	}

	/** `total` ms from `start`, cut into back-to-back windows by weight (equal parts when there are none). No time, no windows:
		every place drawn whole at once. */
	inline std::vector<Window> Split(Ms start, Ms total, const std::vector<double>& weights)
	{
		std::vector<Window> out(weights.size());
		if (total == 0 || weights.empty())
			return out;
		double sum = 0.0;
		for (size_t i = 0; i < weights.size(); ++i)
			sum += (weights[i] > 0.0) ? weights[i] : 0.0;
		double before = 0.0;
		for (size_t i = 0; i < weights.size(); ++i)
		{
			const double w = (sum > 0.0) ? ((weights[i] > 0.0) ? weights[i] : 0.0) : 1.0;
			const double whole = (sum > 0.0) ? sum : static_cast<double>(weights.size());
			out[i].fFrom = start + static_cast<Ms>(static_cast<double>(total) * before / whole + 0.5);
			before += w;
			out[i].fTo = start + static_cast<Ms>(static_cast<double>(total) * before / whole + 0.5);
			if (out[i].fTo <= out[i].fFrom)
				out[i].fTo = out[i].fFrom + 1;
		}
		return out;
	}

	/** A box's edge as a pen goes round it: from the top-left, clockwise, closed. */
	inline std::vector<Pt> Perimeter(double l, double t, double r, double b)
	{
		std::vector<Pt> out;
		out.push_back(Pt(l, t));
		out.push_back(Pt(r, t));
		out.push_back(Pt(r, b));
		out.push_back(Pt(l, b));
		out.push_back(Pt(l, t));
		return out;
	}

	/** A ring round a box with `pad` of room, as a hand draws one: begun at the upper left, clockwise on the page (y grows
		downward), and carried a little past where it began, its size drifting a few per cent so the end does not lie on the start. */
	inline std::vector<Pt> HandRing(double l, double t, double r, double b, double pad)
	{
		const double kPi = 3.14159265358979323846;
		const double cx = (l + r) / 2.0, cy = (t + b) / 2.0;
		const double rx = (r - l) / 2.0 + pad, ry = (b - t) / 2.0 + pad;
		const double start = -2.6;					// the upper left: cos -0.86, sin -0.52
		const double sweep = 2.0 * kPi + 0.45;		// round, and some 26 degrees past the start
		const int steps = 120;
		std::vector<Pt> out;
		out.reserve(static_cast<size_t>(steps) + 1);
		for (int i = 0; i <= steps; ++i)
		{
			const double u = static_cast<double>(i) / steps;
			const double a = start + sweep * u;
			const double drift = 1.0 + 0.05 * (u - 0.5);		// 0.975 at the start, 1.025 at the end
			out.push_back(Pt(cx + rx * drift * std::cos(a), cy + ry * drift * std::sin(a)));
		}
		return out;
	}

	/** The bytes of the first ceil(fraction x code points) of a UTF-8 string - a caption written a letter at a time. */
	inline size_t Utf8Prefix(const std::string& s, double fraction)
	{
		if (fraction <= 0.0)
			return 0;
		if (fraction >= 1.0)
			return s.size();
		size_t points = 0;
		for (size_t i = 0; i < s.size(); ++i)
			if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80)
				++points;
		size_t want = static_cast<size_t>(std::ceil(fraction * static_cast<double>(points) - 1e-9));
		if (want == 0)
			return 0;
		size_t seen = 0;
		for (size_t i = 0; i < s.size(); ++i)
			if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80)
			{
				if (seen == want)
					return i;
				++seen;
			}
		return s.size();
	}

	/** How much of a mark is left as it goes by itself: 1 until `fadeAt`, down to 0 over `fadeMs`. fadeAt 0 is never. */
	inline double Fade(Ms fadeAt, Ms fadeMs, Ms now)
	{
		if (fadeAt == 0 || now <= fadeAt)
			return 1.0;
		if (fadeMs == 0 || now >= fadeAt + fadeMs)
			return 0.0;
		return 1.0 - static_cast<double>(now - fadeAt) / static_cast<double>(fadeMs);
	}

	/** Whether it has gone: the end of its fade has come. */
	inline bool Gone(Ms fadeAt, Ms fadeMs, Ms now)
	{
		return fadeAt != 0 && now >= fadeAt + fadeMs;
	}
}

#endif // __KIDMCPMarkMotion_h__

// End, KIDMCPMarkMotion.h.
