//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a formula read and worked out, and the named shapes. See KIDMCPFormula.h.
//
//  THE READING AND THE WORKING OUT ARE IN RUST (2026-11-24): rust/kid-formula, reached through
//   rust/include/kid/kid_formula.h. The text is a person's, read inside InDesign - so the reader this file held (the
//   text made plain, its words, its lines as code, the code worked out, the named shapes: 1,950 lines of C++) went
//   there, line for line, and was held against the C++ answer by answer before it went
//   (a test program). A Program here holds the one there, and hands each question on.
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPFormula.h"

#include "KIDMCPRust.h"
#include "kid/kid_formula.h"

#include <limits>

namespace KIDMCPFormula
{

/* Program
*/
Program::Program() : fProgram(::kid_formula_new())
{
}

Program::Program(const Program& other)
	: fProgram(::kid_formula_clone(other.fProgram)), fAlongName(other.fAlongName), fCurves(other.fCurves), fDeep(other.fDeep), fKind(other.fKind)
{
}

Program& Program::operator=(const Program& other)
{
	if (this != &other)
	{
		KidFormula* const copy = ::kid_formula_clone(other.fProgram);
		::kid_formula_free(fProgram);
		fProgram = copy;
		fAlongName = other.fAlongName;
		fCurves = other.fCurves;
		fDeep = other.fDeep;
		fKind = other.fKind;
	}
	return *this;
}

Program::~Program()
{
	::kid_formula_free(fProgram);
}

void Program::Took(void* taken)
{
	KIDMCPRust::Answer& answer = *static_cast<KIDMCPRust::Answer*>(taken);
	fCurves = static_cast<size_t>(answer.NextInt());
	fDeep = answer.NextFlag();
	fKind = answer.NextInt32();
	fAlongName = answer.NextText();
}

bool Program::Compile(const std::string& utf8, std::string& why)
{
	KIDMCPRust::Answer answer(::kid_formula_compile(fProgram, KIDMCPRust::Bytes(utf8), utf8.size()));
	Took(&answer);
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	return true;
}

bool Program::CompileValues(const std::string& utf8, const std::vector<std::string>& given, std::string& why)
{
	KIDMCPRust::Strings names;
	for (size_t i = 0; i < given.size(); ++i)
		names.Add(given[i]);
	KIDMCPRust::Answer answer(::kid_formula_compile_values(fProgram, KIDMCPRust::Bytes(utf8), utf8.size(), names.Spans(), names.Count(), names.Pool(),
														   names.PoolSize()));
	Took(&answer);
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	return true;
}

bool Program::Begin(size_t n, double& from, double& to, std::string& why)
{
	const KIDMCPRust::Answer answer(::kid_formula_begin(fProgram, n));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	from = answer.Real(0);
	to = answer.Real(1);
	return true;
}

bool Program::At(double t, double& x, double& y)
{
	return ::kid_formula_at(fProgram, t, &x, &y) != 0;
}

bool Program::At(double t, double& x, double& y, double& z)
{
	return ::kid_formula_at3(fProgram, t, &x, &y, &z) != 0;
}

void Program::Box(double& left, double& right, double& bottom, double& top) const
{
	double frame[4] = { -10.0, 10.0, -10.0, 10.0 };
	::kid_formula_frame(fProgram, frame);
	left = frame[0];
	right = frame[1];
	bottom = frame[2];
	top = frame[3];
}

double Program::Residual(double x, double y)
{
	return ::kid_formula_residual(fProgram, x, y);
}

void Program::Give(size_t n, double value)
{
	::kid_formula_give(fProgram, n, value);
}

void Program::Work()
{
	::kid_formula_work(fProgram);
}

bool Program::Uses(const std::string& name) const
{
	return ::kid_formula_uses(fProgram, KIDMCPRust::Bytes(name), name.size()) != 0;
}

bool Program::Gives(const std::string& name) const
{
	return ::kid_formula_gives(fProgram, KIDMCPRust::Bytes(name), name.size()) != 0;
}

std::vector<std::string> Program::Names() const
{
	KIDMCPRust::Answer answer(::kid_formula_names(fProgram));
	std::vector<std::string> out;
	while (answer.TextsLeft() > 0)
		out.push_back(answer.NextText());
	return out;
}

double Program::Value(const std::string& name) const
{
	return ::kid_formula_value(fProgram, KIDMCPRust::Bytes(name), name.size());
}


//----------------------------------------------------------------------------------------
// The named shapes
//----------------------------------------------------------------------------------------

const std::vector<Shape>& Shapes()
{
	// The texts are the Rust side's, copied once and kept: a Shape points into them.
	static std::vector<std::string> kTexts;
	static std::vector<Shape> kList;
	static bool made = false;
	if (!made)
	{
		KIDMCPRust::Answer answer(::kid_formula_shapes());
		while (answer.TextsLeft() > 0)
			kTexts.push_back(answer.NextText());
		for (size_t i = 0; i + 3 < kTexts.size(); i += 4)
		{
			Shape shape;
			shape.name = kTexts[i].c_str();
			shape.values = kTexts[i + 1].c_str();
			shape.body = kTexts[i + 2].c_str();
			shape.what = kTexts[i + 3].c_str();
			kList.push_back(shape);
		}
		made = true;
	}
	return kList;
}

bool ShapeFormula(const std::string& name, const std::string& values, std::string& formula, std::string& why)
{
	const KIDMCPRust::Answer answer(::kid_formula_shape(KIDMCPRust::Bytes(name), name.size(), KIDMCPRust::Bytes(values), values.size()));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	formula = answer.Text(0);
	return true;
}

}	// namespace KIDMCPFormula

// End, KIDMCPFormula.cpp.
