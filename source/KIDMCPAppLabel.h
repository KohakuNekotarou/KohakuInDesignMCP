//========================================================================================
//
//  KIDMCPAppLabel.h - the application's labels (app.insertLabel / app.extractLabel), read and written by key for both
//  halves (2026-12-13 - the general form of KIDMCPAppWindowLabel.h's, which uses it): where this plug-in keeps a choice
//  between sessions without a file of its own - InDesign saves them with its defaults.
//
//  THE HOLDER: the session workspace's IScript - where app.insertLabel writes (neither kAppBoss nor the session has one);
//   it outlived a restart (measured 2026-12-11).
//  WRITTEN THROUGH IScriptUtils::SetScriptingTag - the official door to a label's write, a command; an empty value takes
//   the key away.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPAppLabel_h__
#define __KIDMCPAppLabel_h__

#include "IScript.h"
#include "IScriptUtils.h"			// SetScriptingTag
#include "ISession.h"
#include "IWorkspace.h"
#include "RequestContext.h"			// EngineContext - default-constructed: no engine is asking
#include "ScriptData.h"				// ScriptList
#include "Utils.h"

#include <string>

namespace KIDMCPAppLabel
{
	/** A label's key, untranslated. */
	inline PMString Key(const char* key)
	{
		PMString k;
		k.SetCString(key, PMString::kEncodingASCII);
		k.SetTranslatable(kFalse);
		return k;
	}

	/** What app.insertLabel writes on: the session workspace's IScript. nil while there is no session. */
	inline IScript* QueryHolder()
	{
		ISession* const session = GetExecutionContextSession();
		InterfacePtr<IWorkspace> workspace(session != nil ? session->QueryWorkspace() : nil);
		InterfacePtr<IScript> holder(workspace, UseDefaultIID());
		return holder.forget();
	}

	/** The label's value, UTF-8, into value ("" when there is none). @return false when there is no holder yet - nothing read. */
	inline bool Read(const char* key, std::string& value)
	{
		value.clear();
		InterfacePtr<IScript> holder(QueryHolder());
		if (holder == nil)
			return false;
		const PMString got = holder->GetTag(Key(key));
		value = got.GetUTF8String();
		return true;
	}

	/** The label's value, UTF-8; "" when there is none. */
	inline std::string Read(const char* key)
	{
		std::string value;
		Read(key, value);
		return value;
	}

	/** Writes the label; "" takes it away. @return false when InDesign did not take the write. */
	inline bool Write(const char* key, const std::string& utf8)
	{
		InterfacePtr<IScript> holder(QueryHolder());
		Utils<IScriptUtils> scriptUtils;
		if (holder == nil || !scriptUtils.Exists())
			return false;
		PMString value;
		value.SetUTF8String(utf8);
		value.SetTranslatable(kFalse);
		ScriptList list;
		list.push_back(holder);
		return scriptUtils->SetScriptingTag(list, EngineContext(), value, Key(key)) == kSuccess;
	}
}

#endif // __KIDMCPAppLabel_h__

// End, KIDMCPAppLabel.h.
