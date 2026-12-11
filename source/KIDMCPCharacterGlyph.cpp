//========================================================================================
//
//  KIDMCPCharacterGlyph.cpp - character.kesGlyphID / kesActualFont: see KIDMCPCharacterGlyph.h for what is read and why.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ICompositeFont.h"				// ICompositeFont, ICompFontDataSettings
#include "IDataBase.h"
#include "IDocument.h"
#include "IFontFamily.h"
#include "IFrameList.h"
#include "IFrameListComposer.h"
#include "IPMFont.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IStyleNameTable.h"
#include "CompositeFontMgrID.h"			// IID_ICOMPOSITEFONTLIST, IID_ICOMPOSITEFONT
#include "ITextModel.h"
#include "ITextScriptUtils.h"
#include "IWaxGlyphs.h"
#include "IWaxIterator.h"
#include "IWaxLine.h"
#include "IWaxRenderData.h"
#include "IWaxRun.h"
#include "IWaxStrand.h"
#include "K2SmartPtr.h"					// K2::scoped_ptr - the wax iterator is the caller's to delete
#include "RangeData.h"
#include "ScriptData.h"
#include "ScriptingDefs.h"				// en_Nothing
#include "TextIterator.h"
#include "Utils.h"

#include "KIDMCPCharacterGlyph.h"
#include "KIDMCPScriptingDefs.h"

namespace
{
	/** The character a script object is: its story and its place. */
	bool CharacterOf(IScript* script, InterfacePtr<ITextModel>& model, int32& at)
	{
		Utils<ITextScriptUtils> textScripts;
		if (!textScripts)
			return false;
		model.reset(textScripts->QueryTextModel(script));
		if (model == nil)
			return false;
		const RangeData range = textScripts->GetScriptTextRange(script);
		at = range.Start(nil);
		return at >= 0 && at < model->TotalLength();
	}

	/** The glyph drawn for the character at `at` and the font it is drawn in, from the composed line holding it (the story composed
		first where an edit left it damaged - KIDMCPMissingGlyphs' walk). False when no composed line holds it. */
	bool Drawn(ITextModel* model, int32 at, Text::GlyphID& glyph, InterfacePtr<IPMFont>& font)
	{
		InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
		IDataBase* const db = ::GetDataBase(model);
		if (strand == nil || db == nil)
			return false;
		// COMPOSING DIRTIES THE DOCUMENT: a read leaves a clean document clean (KIDMCPTableWhere's rule).
		IDataBase::SaveRestoreModifiedState keepClean(db);
		InterfacePtr<IFrameList> frames(strand, UseDefaultIID());
		if (frames != nil && frames->GetFirstDamagedFrameIndex() != -1)
		{
			InterfacePtr<IFrameListComposer> composer(frames, UseDefaultIID());
			if (composer != nil)
				composer->RecomposeThruLastFrame();
		}
		K2::scoped_ptr<IWaxIterator> iter(strand->NewWaxIterator());
		if (iter == nil)
			return false;
		int32 offset = 0;
		IWaxLine* const line = iter->GetFirstWaxLine(at, &offset);
		// An overset line holds no glyphs (KIDMCPMissingGlyphs: its parcel key invalid, its run count 0). Nor does the damaged line
		// past the first overset one: it can still name a frame and hold runs, an older composition's - another character's glyph.
		if (line == nil || !line->GetParcelKey().IsValid() || line->IsDamaged() || line->GetRunCount() == 0)
			return false;
		const int32 lineFrom = line->TextOrigin();
		if (at < lineFrom || at >= lineFrom + line->GetTextSpan())
			return false;
		for (int32 r = 0; r < line->GetRunCount(); ++r)
		{
			InterfacePtr<IWaxRun> run(line->QueryRun(r));
			InterfacePtr<IWaxGlyphs> glyphs(run, UseDefaultIID());
			InterfacePtr<IWaxRenderData> render(run, UseDefaultIID());
			if (glyphs == nil)
				continue;
			const int32 runFrom = line->TextOrigin(run);
			if (at < runFrom || at >= runFrom + glyphs->GetCharCount())
				continue;
			int32 first = 0, count = 0;
			glyphs->MapCharsToGlyphs(at - runFrom, 1, &first, &count);
			if (count <= 0 || first < 0 || first >= glyphs->GetGlyphCount())
				return false;
			glyph = glyphs->GetGlyphAt(first);
			font.reset(render != nil ? render->QueryFont() : nil);
			// A ligature's glyph stands at its first character; the characters after it keep the font's space glyph in their
			// places, the ligature's width split among them (measured 2026-11-08, a probe: "fi" in Kozuka Mincho
			// Pr6N - 112 at f, 1 at i; ligatures off - f 71, i 74, a space 1). Such a place reads the ligature's glyph.
			if (font != nil)
			{
				const Text::GlyphID space = font->GetGlyphID(UTF32TextChar(0x20));
				TextIterator character(model, at);
				if (glyph == space && font->GetGlyphID(*character) != space)
				{
					// The glyph before the spaces stands for a ligature only when it is not its own character's glyph: a tab drawn
					// with the space glyph after a plain letter is no part of one, and reads the glyph it is drawn with.
					for (int32 g = first - 1; g >= 0; --g)
					{
						const Text::GlyphID before = glyphs->GetGlyphAt(g);
						if (before == space)
							continue;
						int32 charOffset = 0, charCount = 0;
						glyphs->MapGlyphsToChars(g, 1, &charOffset, &charCount);
						TextIterator owner(model, runFrom + charOffset);
						if (font->GetGlyphID(*owner) != before)
							glyph = before;
						break;
					}
				}
			}
			return true;
		}
		return false;
	}

	ScriptData Nothing()
	{
		ScriptData out;
		out.SetEnumeration(ScriptID(en_Nothing));
		return out;
	}

	/** For a character drawn in one of the document's composite fonts, the font of the composite's setting that takes it - in
		Font.name's form, "family<tab>style"; empty when `drawn` is none of them. The run's own font is the composite font itself
		(measured 2026-11-08: "GL-Comp" and an empty style, for an A and a U+3042 alike). The setting is the last whose range holds the
		character (ICompositeFont.h: the later ones take precedence), else the first - the composite font's base, its kanji. How a
		composite font is listed and its settings read: SnpPerformCompFont.cpp. */
	PMString ComponentFontName(IDataBase* db, IPMFont* drawn, UTF32TextChar ch)
	{
		const PMString none;
		InterfacePtr<IDocument> doc(db, db->GetRootUID(), UseDefaultIID());
		InterfacePtr<IStyleNameTable> composites(doc != nil ? doc->GetDocWorkSpace() : UIDRef(nil, kInvalidUID), IID_ICOMPOSITEFONTLIST);
		if (composites == nil)
			return none;
		PMString family;
		drawn->AppendFamilyNameNative(family);
		for (int32 i = 0; i < composites->GetNumStyles(); ++i)
		{
			InterfacePtr<ICompositeFont> composite(db, composites->GetNthStyle(i), IID_ICOMPOSITEFONT);
			if (composite == nil || (composite->GetNativeFontFamilyName() != family && composite->GetFontFamilyName() != family))
				continue;
			// The character it is remapped to is written whether it is asked for or not: a nil place for it crashed InDesign (measured
			// 2026-11-08 - CompFontMgr.rpln writes through the pointer it is given, the header's default nil notwithstanding).
			// The setting comes with a reference of its own (the implementation releases each one it passes over).
			UTF32TextChar remap = ch;
			InterfacePtr<ICompFontDataSettings> setting(composite->GetCharClass(ch, &remap));
			if (setting == nil && composite->GetCharClassLength() > 0)
				setting.reset(composite->GetCharClass(static_cast<int32>(0)));
			const UID fontUID = (setting != nil) ? setting->GetFontUID() : kInvalidUID;
			if (fontUID == kInvalidUID || !db->IsValidUID(fontUID))
				return none;
			// The font of a setting is in the composite font's own database (SnpPerformCompFont.cpp ReportCompFontData).
			InterfacePtr<IFontFamily> font(db, fontUID, UseDefaultIID());
			if (font == nil)
				return none;
			PMString name(font->GetFamilyNameNative());
			name.Append(PMString("\t"));
			name.Append(setting->GetFontStyle());
			return name;
		}
		return none;
	}
}	// anonymous namespace


ErrorCode KIDMCPCharacterGlyph::GetGlyphID(IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<ITextModel> model;
	int32 at = 0;
	if (!CharacterOf(script, model, at))
	{
		why = "kesGlyphID is read of a character of a story";
		return kFailure;
	}
	Text::GlyphID glyph = 0;
	InterfacePtr<IPMFont> font;
	ScriptData out;
	if (Drawn(model, at, glyph, font))
	{
		// A composite font's run holds each glyph as the index of the composite's setting that draws it, times 65536, plus the glyph's
		// ID in that setting's font (measured 2026-11-08: A, U+3042 and 1 through a composite font 0x40022, 0x1034B and 0x50012 - its
		// roman, kana and figure settings, 4, 1 and 5; Minion Pro's own A and 1 are 34 and 18, Kozuka Mincho's U+3042 843). The ID in
		// the font that draws it - kesActualFont's - is the low half.
		if (font != nil && glyph > 0xFFFF)
		{
			TextIterator character(model, at);
			if (!ComponentFontName(::GetDataBase(model), font, *character).empty())
				glyph &= 0xFFFF;
		}
		out.SetInt32(static_cast<int32>(glyph));
	}
	else
		out = Nothing();
	data->AppendReturnData(script, ScriptID(p_KIDMCPCharGlyphID), out);
	return kSuccess;
}


ErrorCode KIDMCPCharacterGlyph::GetActualFont(IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<ITextModel> model;
	int32 at = 0;
	if (!CharacterOf(script, model, at))
	{
		why = "kesActualFont is read of a character of a story";
		return kFailure;
	}
	Text::GlyphID glyph = 0;
	InterfacePtr<IPMFont> font;
	ScriptData out;
	if (Drawn(model, at, glyph, font) && font != nil)
	{
		TextIterator character(model, at);
		PMString name = ComponentFontName(::GetDataBase(model), font, *character);
		if (name.empty())
		{
			// Font.name's form: the family, a tab, the style - the native names, as appliedFont.name gives them (measured 2026-11-08 on
			// a Japanese InDesign: Kozuka Mincho's Japanese family name, a tab, "R" - AppendFamilyName gave the English one).
			PMString style;
			font->AppendFamilyNameNative(name);
			font->AppendStyleNameNative(style);
			// Never a tab with nothing after it: that is no font's name, and a script hands the answer back to appliedFont (an
			// appliedFont of such a name was among the last calls before InDesign stopped, 2026-11-08 - not pinned down).
			if (!style.empty())
			{
				name.Append(PMString("\t"));
				name.Append(style);
			}
		}
		name.SetTranslatable(kFalse);
		out.SetPMString(name);
	}
	else
		out = Nothing();
	data->AppendReturnData(script, ScriptID(p_KIDMCPActualFont), out);
	return kSuccess;
}

// End, KIDMCPCharacterGlyph.cpp.
