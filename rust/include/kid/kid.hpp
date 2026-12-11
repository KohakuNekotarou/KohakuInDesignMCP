/* kid.hpp - an answer of the Rust parts (kid.h) held from C++: given back when the holder goes, and read with bounds, so
   that a list shorter than expected reads as zeros and empty texts rather than past its end.

   Shared by the two Kohaku plug-ins that link the Rust parts (2026-11-25): KIDMCP (source\KIDMCPRust.h takes these
   names into its own namespace) and KCM (Kohaku Change Marker). Nothing of the InDesign SDK, and all of it inline: the
   offline tests of the parts include it as it is.

   The small parts share one answer: a "yes" or a "no" with its reason, and three lists - whole numbers, real numbers,
   texts - whose meaning the question's own declaration states. */

#ifndef KID_HPP
#define KID_HPP

#include "kid.h"

#include <string>
#include <vector>

namespace KidRust
{
	inline const uint8_t* Bytes(const std::string& s)
	{
		return reinterpret_cast<const uint8_t*>(s.data());
	}

	/** An answer of the Rust side's, given back when this goes. */
	class Answer
	{
	public:
		explicit Answer(KidAnswer* answer) : fAnswer(answer), fInts(nullptr), fIntCount(0), fReals(nullptr), fRealCount(0), fNextInt(0), fNextReal(0), fNextText(0)
		{
			::kid_ints(fAnswer, &fInts, &fIntCount);
			::kid_reals(fAnswer, &fReals, &fRealCount);
			fTextCount = ::kid_texts(fAnswer);
		}
		~Answer() { ::kid_free(fAnswer); }

		bool Ok() const { return ::kid_ok(fAnswer) != 0; }

		/** The reason of a "no". */
		std::string Why() const
		{
			const uint8_t* text = nullptr;
			size_t length = 0;
			::kid_why(fAnswer, &text, &length);
			if (text != nullptr && length > 0)
				return std::string(reinterpret_cast<const char*>(text), length);
			return "the Rust part gave no answer";		// no memory for the answer itself
		}

		size_t Ints() const { return fIntCount; }
		size_t Reals() const { return fRealCount; }
		size_t Texts() const { return fTextCount; }

		long long Int(size_t i) const { return (fInts != nullptr && i < fIntCount) ? fInts[i] : 0; }
		double Real(size_t i) const { return (fReals != nullptr && i < fRealCount) ? fReals[i] : 0.0; }
		std::string Text(size_t i) const
		{
			const uint8_t* text = nullptr;
			size_t length = 0;
			::kid_text(fAnswer, i, &text, &length);
			return (text != nullptr && length > 0) ? std::string(reinterpret_cast<const char*>(text), length) : std::string();
		}

		/** The lists read in order, each call taking the next entry: how an answer laid out as records is read. */
		long long NextInt() { return Int(fNextInt++); }
		int NextInt32() { return static_cast<int>(Int(fNextInt++)); }
		bool NextFlag() { return Int(fNextInt++) != 0; }
		double NextReal() { return Real(fNextReal++); }
		std::string NextText() { return Text(fNextText++); }
		size_t IntsLeft() const { return fNextInt < fIntCount ? fIntCount - fNextInt : 0; }
		size_t RealsLeft() const { return fNextReal < fRealCount ? fRealCount - fNextReal : 0; }
		size_t TextsLeft() const { return fNextText < fTextCount ? fTextCount - fNextText : 0; }

	private:
		Answer(const Answer&);
		Answer& operator=(const Answer&);

		KidAnswer*		fAnswer;
		const int64_t*	fInts;
		size_t			fIntCount;
		const double*	fReals;
		size_t			fRealCount;
		size_t			fTextCount;
		size_t			fNextInt, fNextReal, fNextText;
	};

	/** Strings a question is asked with, one after another in one pool: what a question takes as pool and spans. */
	class Strings
	{
	public:
		void Add(const std::string& s)
		{
			KidSpan span;
			span.off = fPool.size();
			span.len = s.size();
			fPool += s;
			fSpans.push_back(span);
		}
		const uint8_t* Pool() const { return Bytes(fPool); }
		size_t PoolSize() const { return fPool.size(); }
		const KidSpan* Spans() const { return fSpans.empty() ? nullptr : &fSpans[0]; }
		size_t Count() const { return fSpans.size(); }

	private:
		std::string				fPool;
		std::vector<KidSpan>	fSpans;
	};
}

#endif /* KID_HPP */
