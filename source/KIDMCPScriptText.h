//========================================================================================
//
//  KIDMCPScriptText.h - the text a script object stands for: its story and its range. One reading for the entries a script
//  asks of a story or of any text object alike (kesMissingGlyphs, kesOverrides, kesPageReferences, kesRunInStyles).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPScriptText_h__
#define __KIDMCPScriptText_h__

#include "IScript.h"
#include "ITextModel.h"
#include "ITextScriptUtils.h"		// QueryTextModel / GetScriptTextRange - the text a script object stands for (basicme)
#include "RangeData.h"
#include "Utils.h"

namespace KIDMCPScriptText
{
	/** The story a script object is of, and the range [from, to) of it the object covers: a Story is the whole of its story
		(the object is the text model itself); a text object - a text, a character, a word, a line, a paragraph, an insertion
		point - is its own range. False for an object that is no text. */
	inline bool StoryAndRange(IScript* script, InterfacePtr<ITextModel>& model, int32& from, int32& to)
	{
		model.reset(static_cast<ITextModel*>(script->QueryInterface(IID_ITEXTMODEL)));
		if (model != nil)
		{
			from = 0;
			to = model->TotalLength();
			return true;
		}
		Utils<ITextScriptUtils> textScripts;
		if (!textScripts)
			return false;
		model.reset(textScripts->QueryTextModel(script));
		if (model == nil)
			return false;
		const RangeData range = textScripts->GetScriptTextRange(script);
		from = range.Start(nil);
		to = range.End();
		return true;
	}
}

#endif // __KIDMCPScriptText_h__
