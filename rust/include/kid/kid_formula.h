/* kid_formula.h - the C entry points of the formula reader (rust/kid-formula, in kohaku_idmcp.lib).

   The plug-in's KIDMCPFormula.cpp is the one caller: its class Program holds a KidFormula.

   A PROGRAM IS HELD BY THE CALLER: made with kid_formula_new (or kid_formula_clone, a copy that is given back on its
   own) and given back with kid_formula_free. One program is asked by one thread at a time.
   The questions asked once for a formula answer with kid.h's answer. The ones asked for every point of a curve answer
   straight; a fault inside one of them is "no point" or "not a number".

   A PROGRAM'S STATE, as the two readings answer it whether they read or not: three whole numbers (how many curves; deep;
   1 polar, 2 an equation, 0 neither) and one text (the name that runs along the curve). */

#ifndef KID_FORMULA_H
#define KID_FORMULA_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidFormula KidFormula;

KidFormula* kid_formula_new(void);
KidFormula* kid_formula_clone(const KidFormula* program);
void        kid_formula_free(KidFormula* program);

/* Reads a formula. The answer: yes, or why not - and, either way, the program's state. */
KidAnswer* kid_formula_compile(KidFormula* program, const uint8_t* utf8, size_t size);
/* Reads a formula as lines worked out from names given beforehand (spans of pool). The answer as kid_formula_compile's. */
KidAnswer* kid_formula_compile_values(KidFormula* program, const uint8_t* utf8, size_t size, const KidSpan* given, size_t given_count,
                                      const uint8_t* pool, size_t pool_size);
/* Makes curve n the one kid_formula_at walks. The answer: two real numbers (from, to) - or why not. */
KidAnswer* kid_formula_begin(KidFormula* program, size_t n);

/* The point at t, written to x and y (z); 1 where the curve has one. */
int32_t kid_formula_at(KidFormula* program, double t, double* x, double* y);
int32_t kid_formula_at3(KidFormula* program, double t, double* x, double* y, double* z);
/* The box an equation is looked for in: left, right, bottom, top. */
void    kid_formula_frame(KidFormula* program, double out[4]);
/* An equation's left side minus its right at (x, y); not a number where it has no value. */
double  kid_formula_residual(KidFormula* program, double x, double y);

/* The value of the nth name given beforehand; every line worked out; what the lines say of a name. */
void    kid_formula_give(KidFormula* program, size_t n, double value);
void    kid_formula_work(KidFormula* program);
int32_t kid_formula_gives(KidFormula* program, const uint8_t* name, size_t size);
int32_t kid_formula_uses(KidFormula* program, const uint8_t* name, size_t size);
double  kid_formula_value(KidFormula* program, const uint8_t* name, size_t size);
/* The names the lines give values to, each once, in the order they are first given. The answer: the names, as texts. */
KidAnswer* kid_formula_names(KidFormula* program);

/* Every named shape, in the order a list shows them. The answer: four texts a shape (name, values, body, what it is). */
KidAnswer* kid_formula_shapes(void);
/* The formula of a named shape with the values given. The answer: text 0 is the formula - or why not. */
KidAnswer* kid_formula_shape(const uint8_t* name, size_t name_size, const uint8_t* values, size_t values_size);

#ifdef __cplusplus
}
#endif

#endif /* KID_FORMULA_H */
