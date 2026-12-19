//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the CPython this plug-in carries, hosted in the process (2026-11-13).
//
//  WHAT IT IS. python.org's Windows embeddable package, unchanged, in a folder next to the .pln
//   (third_party/cpython/fetch.ps1 says which one and fetches it). This file finds that folder's python3NN.dll, loads it by
//   its full path, starts the interpreter in it and runs scripts in it - as text or as a file - giving back the last
//   expression's value, what was printed and, when it went wrong, the traceback and the script's own line.
//
//  IT KNOWS NOTHING OF INDESIGN - no SDK header - and no CPython header either: the functions are found in the DLL by name
//   (the Stable ABI's, and the initialization functions CPython 3.14 added). So it is built and tested outside InDesign with
//   the real CPython (a test program), and the plug-in loads on a PC where the folder is missing: asking for Python
//   there is refused in words.
//
//  NOTHING OF THE PC'S OWN PYTHON. The package's python3NN._pth makes the interpreter ignore the registry and every PYTHON*
//   environment variable; the DLL comes from the folder by its full path. A Python installed on the PC is never looked at.
//
//  WHAT A PROCESS THAT HOSTS IT MUST KNOW
//   - Start() and every run are for ONE thread, the one that called Start() first (InDesign's main thread). The interpreter
//     is held by that thread between runs as well, so a thread a script started moves only while a script runs.
//   - A start that fails is never tried a second time in the process (the interpreter half started is not to be trusted).
//   - The interpreter is never finalized. Shutdown(), at the process's end, does what a script's author counts on - atexit
//     functions run, files left open are written out - and nothing that could wait for a thread.
//   - A script runs with the process's rights: it can end the process (os._exit) or break it (ctypes). sys.exit() does not
//     end it - it ends the script.
//
//========================================================================================
#ifndef __KIDMCPPython_h__
#define __KIDMCPPython_h__

#include <string>
#include <utility>
#include <vector>

#include "KIDMCPWire.h"

namespace KIDMCPPython
{
	// The CPython in the folder: its python3NN.dll's full path (the highest NN the folder holds). False, and in why what is
	// missing, unless the DLL, its python3NN._pth and its python3NN.zip (a whole zip archive) are there. Loads nothing.
	bool Locate(const std::wstring& folder, std::wstring& dll, std::string& why);

	// Starts the interpreter of the folder, once. True as well when it is started already (the folder is then not looked at).
	// False, and why - nothing of it ends the process.
	bool Start(const std::wstring& folder, std::string& why);
	bool Started();

	// "3.14.10" - the started interpreter's version; empty before a start.
	std::string Version();

	// At the process's end, on the thread of Start(): atexit functions run, the kept names are let go (a file a script left
	// open is written out). No run is taken after it. Nothing happens before a start, during a run or a second time.
	void Shutdown();

	// What a run gave. Every text is UTF-8.
	struct Outcome
	{
		bool		hasValue = false;	// the script's last statement was an expression, and not None
		bool		none = false;		// ... it was an expression, and it gave None (false for a script that ends on a statement)
		std::string	value;				// its repr(), up to 1,000,000 characters
		bool		valueCut = false;	// ... and it was longer
		std::string	printed;			// what went to sys.stdout and sys.stderr, in the order written, up to 1,000,000 characters
		bool		printedCut = false;	// ... and more was written
		std::string	error;				// empty, or the traceback - the script's frames only (sys.exit() comes as SystemExit)
		int			errorLine = 0;		// the line of the script itself where it went wrong (the deepest frame that is the script's); 0 unknown
		std::string	errorSource;		// that line's text, without the blanks around it
		bool		stopped = false;	// a RequestStop() ended it (error is then the KeyboardInterrupt's traceback)
		std::string	note;				// empty, or what the runner itself has to say of this run, in whole lines: the modules of
										// the script's own files that were forgotten before it, because a file changed since its import
	};

	// What the host hands one run by name (a script's arguments). Each value crosses as it does for Provide (below), and
	// the pairs go - as a tuple of (name, value) - to the function a module of the host's left at _kidmcp_host._begin,
	// called at every run's start before the script's first statement, with them (an empty tuple for a run handed nothing)
	// and the dict of the names the script runs among. What that function raises is the run's error, and the script does
	// not run. No such function: nothing is done with them.
	typedef std::vector<std::pair<std::string, KIDMCPWire> > Given;

	// Runs a script given as text (UTF-8; a byte order mark at its head is skipped). name is what a traceback calls it
	// ("<run_python 3>"). fresh: it runs as a program of its own - names of its own that are gone when it ends; otherwise
	// among the names the runs before it left (and it leaves its own). Both see __name__ == "__main__".
	// False and why when it did not run at all: not started, another thread than Start()'s, a script running already,
	// after Shutdown(), a text that is not UTF-8. True otherwise - also when the script raised (out.error says so).
	// asText (2026-11-30 - run_python text=true): out.value is the value as text - a str as it is, anything else as
	// indesign.es_str spells it (ExtendScript's String()) - not its repr().
	bool RunText(const std::string& utf8, const std::string& name, bool fresh, Outcome& out, std::string& why, const Given* given = nullptr,
				 bool asText = false);

	// Runs a file. Its bytes go to Python as they are (so a byte order mark and a "coding:" line mean what they mean to
	// Python). While it runs __file__ and sys.argv[0] are its full path and its folder leads sys.path.
	bool RunFile(const std::wstring& path, bool fresh, Outcome& out, std::string& why, const Given* given = nullptr, bool asText = false);

	// Calls a function of one of the host's own modules (InstallModule) with these values, each crossing as it does for
	// Provide: what InDesign does with a function a script handed it - the module keeps the script's function and calls it.
	// out is a run's: the returned value's repr() (hasValue false for None), what it printed, a traceback when it raised -
	// its own frames, with the line of the deepest one that is neither the host's nor a quiet module's.
	// OUTSIDE A RUN it is a run of its own: one at a time, and RequestStop stops it.
	// INSIDE A SCRIPT'S RUN - the host called back while it answers that script (a function of Provide's) - it is a call
	//  of that run: what it prints is the run's (out.printed stays empty), what it raises is told here and not raised in
	//  the script - except the run's own stop: that ends the call (out.stopped) and goes on to the script when the host
	//  returns to it.
	// False and why when nothing was called: not started, another thread than Start()'s, after Shutdown(), a stop still
	// on its way to the script, or the running script outside Python (inside a system function it called through ctypes,
	// which lets go of Python - one that runs a message loop lets the host be called from in there).
	bool Call(const std::string& module, const std::string& function, const std::vector<KIDMCPWire>& values, Outcome& out, std::string& why);

	// Asks the running script to stop; from any thread. The first request raises KeyboardInterrupt in the script once, at
	// its next step (its finally blocks run). A second request for the same run raises it again and again until the run is
	// over - for a script that swallows the first. A script inside a long call of C code (not time.sleep: that one sleeps in
	// short slices here) takes the request when the call returns. With no script running nothing happens, now or later.
	void RequestStop();

	// A script is running (any thread may ask).
	bool Running();


	// A function of the host's that scripts call: false is a refusal, answer then a kError (one that says nothing is given
	// words). It is called on the thread of Start() only, and never after Shutdown().
	typedef bool (*HostCall)(const std::vector<KIDMCPWire>& arguments, KIDMCPWire& answer);

	// Makes call callable from Python as _kidmcp_host.<name>(*values), from the next statement on. A value crosses as a
	// tuple whose first item names its kind:
	//    ('n',)  ('b', True)  ('i', 3)  ('f', 1.5)  ('s', 'text')  ('l', (value, ...))  ('r', ((name, value), ...))
	//    ('o', specifier, class)  ('e', code, name)  ('u', points)  ('d', microseconds since 1970)  ('p', path)
	//    ('c', number - a function)
	// (A text is UTF-8 but for a lone surrogate, which goes as its own three bytes - Python's surrogatepass - 2026-11-16.)
	// and the answer comes back the same way - a refusal as ('!', code, words), a value, not an exception. Python raises
	// TypeError for an argument of another shape (and OverflowError for an integer beyond 64 bits) without calling the host.
	// From a thread a script started, and during Shutdown(), the function answers a refusal without calling the host.
	// The same name given again replaces the function. False and why: before Start(), after Shutdown(), on another thread,
	// no name or no function, a name _kidmcp_host has already for something of its own.
	bool Provide(const char* name, HostCall call, std::string& why);

	// Makes a module of the host's own from its source (UTF-8): "import <name>" finds it from then on, and a traceback
	// through it shows its lines (it calls the file "<name>"). The same name given again replaces the module for imports
	// made after. False and why - and no module of that name - when the source does not compile or raises as it runs;
	// before Start(), after Shutdown(), on another thread, while a script runs.
	bool InstallModule(const char* name, const std::string& source, std::string& why);
}

#endif // __KIDMCPPython_h__
