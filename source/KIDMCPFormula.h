//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a FORMULA, as a person writes one, read and worked out: what pageItem.kesPlot draws
//  (KIDMCPFormulaPath) and the named shapes of pageItem.kesShape (2026-11-12).
//
//  WHAT A FORMULA IS. Lines of `name = expression`, one to a line or parted by `;`, worked out from the top for every point
//   of the curve:
//       x = cos(3*t); y = sin(2*t)                 a curve by its x and y, t running along it
//       r = cos(4*theta)                           a polar curve: r at the angle
//       y = sin(x)                                 a graph
//       k = 5; t = 0 .. 2*pi; r = 1 + 0.3*cos(k*t) a value given a name, and where t runs from and to
//       i = 1 .. 12 step 1; r = i / 12             a stepped range: one curve for each of its values
//       x^2 + y^2 = 1                              an EQUATION: the line where it holds, looked for in a box
//       y^2 = x^3 - x; x = -2 .. 2; y = -2 .. 2    ... the box being the ranges of x and y (-10 .. 10 with none)
//   y points UP, as in a mathematics book. Angles are radians (deg() and rad() turn one into the other).
//  AN EQUATION IS A LINE WHOSE LEFT SIDE IS MORE THAN ONE NAME (2026-11-15): x^2 + y^2 = 1, 2x = y, (y) = x^2. A name and =
//   gives the name its value, as ever (y = sin(x) is a graph). One equation to a formula. x and y are what it is solved
//   for: they take a range (the box), never a value, and nothing runs along a curve. The other lines are worked out
//   first, wherever they stand, and may use x and y; a stepped range draws the equation at each of its values (contours).
//  WHICH NAME RUNS ALONG THE CURVE: the one given a range without a step (t = 0 .. 2*pi) - or, with no such line, the one
//   name the formula uses and never gives a value (t, x, theta, anything), from 0 to 2*pi. A polar curve with neither
//   (r = 2) is drawn round by its angle.
//  WHAT IS DRAWN: x and y where the formula gives both; r (at the angle theta when it gives one, the running name's value
//   otherwise) for a polar curve; y alone against the running name, or x alone, for a graph.
//  A CURVE IN SPACE (2026-11-16): z as well - x = cos(t); y = t/6; z = sin(t) is a helix - z toward the eye; KIDMCPPicture
//   holds it by the formula's spin, tip, roll and distance (kesTurn's meanings) and draws what the eye sees.
//  WRITTEN AS A PERSON WRITES: 2t, 3cos(t), 2(t + 1) and 2pi multiply; ^ is a power (2^-1, and -t^2 is -(t^2)); % is the
//   remainder; < > <= >= == != give 1 or 0 for if(test, then, otherwise). Full-width characters, a Greek pi or theta, the
//   multiplication and division signs and a real minus sign are read as their plain forms, and `~` between two values is `..`.
//
//  The standard library only - no SDK header - so a test program builds and runs it outside InDesign.
//  THE READING AND THE WORKING OUT ARE IN RUST since 2026-11-24 (rust/kid-formula): a Program holds one there, and what is
//   declared here hands each question on (KIDMCPFormula.cpp).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPFormula_h__
#define __KIDMCPFormula_h__

#include <cstddef>
#include <string>
#include <vector>

struct KidFormula;		// rust/include/kid/kid_formula.h: a formula as the Rust side holds it

namespace KIDMCPFormula
{
	/** A value past this, either way, is no point of a curve: tan() on its way to a pole, a division by nearly nothing. The
		curve breaks there, as it does where a value is not a number at all. */
	const double kWild = 1.0e9;

	/** The most curves one formula draws (the values of its stepped ranges, multiplied). */
	const size_t kMostCurves = 5000;

	/** One formula, read once and worked out as often as asked. */
	class Program
	{
	public:
		Program();

		/** Reads `utf8`. @return false with `why` in words a person can act on; the program then draws nothing. */
		bool Compile(const std::string& utf8, std::string& why);

		/** How many curves the formula draws: one, or one for every value of its stepped ranges. 0 before Compile. */
		size_t Curves() const { return fCurves; }

		/** Makes curve `n` (0 to Curves() - 1) the one At() walks: the stepped names set, the lines worked out once, and where
			the running name goes from and to. @return false with `why` when the range's ends are not numbers. */
		bool Begin(size_t n, double& from, double& to, std::string& why);

		/** The point at `t` of the curve Begin chose, in the formula's own units, y up.
			@return false where the curve has no point: a value that is not a number, or one past kWild. */
		bool At(double t, double& x, double& y);

		/** (2026-11-16) True when the curve is in space: the formula gives z by a plain line - x to the right, y up, z toward
			the eye (KIDMCPPicture draws it as the eye sees it). Not an equation's, nor a z that runs along the curve or has a
			range. */
		bool Deep() const { return fDeep; }

		/** The point at `t` in space: as At, and z - 0 for a formula that is not Deep.
			@return false where the curve has no point (z too: not a number, or past kWild). */
		bool At(double t, double& x, double& y, double& z);

		/** The name that runs along the curve. */
		const std::string& Along() const { return fAlongName; }

		/** True when the formula draws r at an angle. */
		bool Polar() const { return fKind == 1; }

		// ---- An equation (x^2 + y^2 = 1): no name runs. Begin chooses the curve as ever; its from and to mean nothing, and
		//      At gives no point.

		/** True when the formula is an equation in x and y. */
		bool Equation() const { return fKind == 2; }

		/** The box the equation is looked for in, for the curve Begin chose: the ranges of x and y, -10 .. 10 for one with none. */
		void Box(double& left, double& right, double& bottom, double& top) const;

		/** The equation's left side minus its right at (x, y), for the curve Begin chose: 0 where it holds - not a number
			where a side has no value, or is past kWild. */
		double Residual(double x, double y);

		// ---- A formula that draws nothing: values worked out from names given beforehand (text.kesStyleEach - a character's
		//      size from its number). No name runs, and a range is refused.

		/** Reads `utf8` as lines worked out from the names in `given`, each of which has a value before the first line (Give).
			@return false with `why`: unreadable, a range, a name with no value, a given name given another. */
		bool CompileValues(const std::string& utf8, const std::vector<std::string>& given, std::string& why);

		/** The value of the nth name of CompileValues' `given`, for the next Work. */
		void Give(size_t n, double value);

		/** Every line worked out, from the top. */
		void Work();

		/** Whether a line gives `name` a value; and that value after Work (not a number when no line does). */
		bool Gives(const std::string& name) const;
		double Value(const std::string& name) const;

		/** Whether any line reads `name` - so that what is costly to give (where a character stands) is worked out only for a
			formula that asks. */
		bool Uses(const std::string& name) const;

		/** The names the lines give values to, each once, in the order they are first given. */
		std::vector<std::string> Names() const;

		// A program is copied whole: the copy reads and is worked out on its own.
		Program(const Program& other);
		Program& operator=(const Program& other);
		~Program();

	private:
		/** What the reading left to be asked without a call: how many curves, in space or not, what kind, the running name. */
		void Took(void* answer);

		::KidFormula*		fProgram;			///< the program itself, in Rust (rust/kid-formula): read there, worked out there
		std::string			fAlongName;
		size_t				fCurves = 0;
		bool				fDeep = false;		///< z given by a plain line (Deep)
		int					fKind = 0;			///< 1 polar, 2 an equation, 0 neither
	};

	/** A named shape: its values (what a caller may change) and the lines that draw it. */
	struct Shape
	{
		const char*	name;
		const char*	values;		///< "k = 4; d = 1" - each a name and what it is when left alone
		const char*	body;		///< the rest of the formula
		const char*	what;		///< one sentence for a person: what it looks like and what each value does
	};

	/** Every named shape, in the order a list shows them. */
	const std::vector<Shape>& Shapes();

	/** The formula of the shape called `name` (case does not matter), its values replaced by those `values` gives
		("k = 7; d = 2" - any of them, in any order).
		@return false with `why`: no such shape (the names are listed), or a value the shape does not have. */
	bool ShapeFormula(const std::string& name, const std::string& values, std::string& formula, std::string& why);
}

#endif // __KIDMCPFormula_h__

// End, KIDMCPFormula.h.
