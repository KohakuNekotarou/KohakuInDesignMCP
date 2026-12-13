//========================================================================================
//
//  KIDMCPLogReader.cpp - IKIDMCPLogReader on kSessionBoss: the UI half's dialog reading the command log (KIDMCPLog.h).
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IKIDMCPLogReader.h"

#include "CPMUnknown.h"

#include "KIDMCPID.h"
#include "KIDMCPClipboard.h"		// ScriptSetText - the dialog's Copy
#include "KIDMCPLog.h"
#include "KIDMCPPython.h"			// Running - one script at a time
#include "KIDMCPPythonLang.h"		// RunText - a line typed into the dialog

/** Hands the dialog the log's lines; holds nothing of its own. */
class KIDMCPLogReader : public CPMUnknown<IKIDMCPLogReader>
{
public:
	KIDMCPLogReader(IPMUnknown* boss) : CPMUnknown<IKIDMCPLogReader>(boss) {}

	virtual uint64 Lines(uint64 generation, std::vector<std::string>& texts, std::vector<int32>& kinds, std::vector<int32>& flags,
						 uint64& firstSeq)
	{
		try
		{
			return KIDMCPLog::Lines(generation, texts, kinds, flags, firstSeq);
		}
		catch (...)
		{
			// Out of memory copying 2,000 lines: the dialog keeps what it shows, and asks again on its next tick.
			texts.clear();
			kinds.clear();
			flags.clear();
			return generation;
		}
	}

	virtual int32 Held()
	{
		return KIDMCPLog::Held();
	}

	virtual void Clear()
	{
		KIDMCPLog::Clear();
	}


	virtual void RunLine(const std::string& python)
	{
		try
		{
			const std::string head = ">>> " + python;
			if (KIDMCPPython::Running())
			{
				KIDMCPLog::AddOutput(head, "not run: a Python script is running already - Python here runs one script at a time");
				return;
			}
			// Through the language's runner: InDesign sees a script running, and the names a line makes are kept for the next
			// (in the MCP edition they are the ones run_python's scripts keep, and the Stop window stands over a long line).
			const KIDMCPPythonLang::Ran ran = KIDMCPPythonLang::RunText(python, nullptr, std::string(), false, false, "input");
			std::string text = ran.out.note + ran.out.printed;		// (the runner's own words - modules read again - lead)
			const std::string last = !ran.ran ? ("not run: " + ran.why)
									 : (!ran.out.error.empty() ? ran.out.error : (ran.out.hasValue ? ran.out.value : std::string()));
			if (!last.empty())
			{
				if (!text.empty() && text[text.size() - 1] != '\n')
					text += "\n";
				text += last;
			}
			KIDMCPLog::AddOutput(head, text);
		}
		catch (...)
		{
			// (Out of memory putting the answer together: the line ran, and its lines are lost.)
		}
	}

	virtual bool16 Copy(const std::string& utf8, std::string& why)
	{
		return KIDMCPClipboard::ScriptSetText(utf8, why) ? kTrue : kFalse;
	}
};

CREATE_PMINTERFACE(KIDMCPLogReader, kKIDMCPLogReaderImpl)

// End, KIDMCPLogReader.cpp.
