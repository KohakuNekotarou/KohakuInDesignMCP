//! One formula, read once and worked out as often as asked.

use std::collections::BTreeSet;
use std::f64::consts::PI;

use crate::functions::{CONSTANTS, FUNCTIONS, NAN, call, floored_mod, function_called, number, power};
use crate::text::{Kind, Token, plain, said, words};
use crate::{MOST_CURVES, WILD};

const MOST_LINES: usize = 400;
const MOST_LOOPS: usize = 4;

/// What a line of code does.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Do {
    Num,
    Load,
    Add,
    Sub,
    Mul,
    Div,
    Mod,
    Pow,
    Neg,
    Lt,
    Le,
    Gt,
    Ge,
    Eq,
    Ne,
    Call,
}

#[derive(Clone, Copy, Debug)]
struct Op {
    code: Do,
    /// A slot, a function's number, or how many arguments.
    arg: usize,
    value: f64,
}

type Code = Vec<Op>;

#[derive(Clone, Debug, Default)]
struct Line {
    /// The slot given a value.
    target: usize,
    /// Its expression - a range's lower end. An equation's: its left side minus its right, and no name is given a value.
    value: Code,
    /// A range's upper end.
    upper: Code,
    /// A stepped range's step.
    step: Code,
    range: bool,
    stepped: bool,
    equation: bool,
}

#[derive(Clone, Copy, Debug)]
struct Loop {
    slot: usize,
    first: f64,
    step: f64,
    count: usize,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Mode {
    None,
    XY,
    Polar,
    GraphY,
    GraphX,
    Equation,
}

/// One formula, read once and worked out as often as asked.
#[derive(Clone, Debug)]
pub struct Program {
    names: Vec<Vec<u8>>,
    values: Vec<f64>,
    lines: Vec<Line>,
    loops: Vec<Loop>,
    /// compile_values: the slots of the names given beforehand.
    given: Vec<usize>,
    /// The slots of names written straight before a ( - a function meant, when one has no value.
    called: Vec<usize>,
    stack: Vec<f64>,
    along_name: Vec<u8>,
    along: Option<usize>,
    /// The line holding the running name's range; none for 0 .. 2*pi.
    along_line: Option<usize>,
    x: Option<usize>,
    y: Option<usize>,
    r: Option<usize>,
    theta: Option<usize>,
    z: Option<usize>,
    /// z given by a plain line.
    deep: bool,
    mode: Mode,
    curves: usize,
    /// An equation's left side minus its right; empty when the formula is none.
    equation: Code,
    /// The lines holding the ranges of x and y; none for -10 .. 10.
    box_x_line: Option<usize>,
    box_y_line: Option<usize>,
    /// Left, right, bottom, top - of the curve begin chose.
    frame: [f64; 4],
}

impl Default for Program {
    fn default() -> Self {
        Program::new()
    }
}

/// The reader: the words into lines of code.
struct Reader<'a> {
    program: &'a mut Program,
    words: &'a [Token],
    at: usize,
    depth: i32,
    /// Every slot the line being read reads.
    refs: BTreeSet<usize>,
}

impl Reader<'_> {
    fn peek(&self) -> &Token {
        &self.words[self.at]
    }

    fn next(&mut self) -> &Token {
        let at = self.at;
        if self.at + 1 < self.words.len() {
            self.at += 1;
        }
        &self.words[at]
    }

    fn is_op(&self, text: &[u8]) -> bool {
        self.peek().kind == Kind::Op && self.peek().text == text
    }

    /// What stands where the reading stopped, for a refusal's words: 'x' - or the end of the formula.
    fn here(&self) -> Vec<u8> {
        if self.peek().kind == Kind::End { b"the end of the formula".to_vec() } else { said(&[b"'", &self.peek().text, b"'"]) }
    }

    fn emit(code: &mut Code, what: Do, arg: usize, value: f64) {
        code.push(Op { code: what, arg, value });
    }

    fn at_end(&self) -> bool {
        self.peek().kind == Kind::End
    }

    fn skip_separators(&mut self) -> bool {
        let mut any = false;
        while self.peek().kind == Kind::Sep || self.is_op(b",") {
            self.next();
            any = true;
        }
        any
    }

    /// Whether the line that begins here is an equation: it holds an = outside brackets, and what stands before that =
    /// is not one name alone (a name and = gives the name its value, as ever).
    fn equation_ahead(&self) -> bool {
        let mut depth = 0;
        for (i, word) in self.words.iter().enumerate().skip(self.at) {
            if word.kind == Kind::End || word.kind == Kind::Sep {
                return false;
            }
            if word.kind != Kind::Op {
                continue;
            }
            if word.text == b"(" {
                depth += 1;
            } else if word.text == b")" {
                depth -= 1;
            } else if depth <= 0 && word.text == b"," {
                return false;
            } else if depth <= 0 && word.text == b"=" {
                return !(i == self.at + 1 && self.words[self.at].kind == Kind::Name);
            }
        }
        false
    }

    /// One `name = expression [.. expression [step expression]]`. The slots it reads are left in `refs`.
    fn line(&mut self, line: &mut Line) -> Result<(), Vec<u8>> {
        self.refs.clear();
        // An equation: a line with an = outside brackets whose left side is more than one name - x^2 + y^2 = 1, 2x = y,
        // (y) = x^2. Both sides are read, and what the line keeps is left minus right: 0 where the equation holds.
        if self.equation_ahead() {
            line.equation = true;
            self.expression(&mut line.value)?;
            if !self.is_op(b"=") {
                return Err(said(&[b"the equation cannot be read at ", &self.here(), b": its two sides stand either side of one ="]));
            }
            self.next();
            self.expression(&mut line.value)?;
            Self::emit(&mut line.value, Do::Sub, 0, 0.0);
            if self.peek().kind != Kind::Sep && self.peek().kind != Kind::End && !self.is_op(b",") {
                return Err(said(&[b"the equation cannot be read at ", &self.here(), if self.is_op(b"=") { b": one = to an equation" } else { b"" }]));
            }
            return Ok(());
        }
        if self.peek().kind != Kind::Name {
            return Err(said(&[b"a line begins with a name and = (x = cos(t)): this one begins with '", &self.peek().text, b"'"]));
        }
        let name = self.next().text.clone();
        if !self.is_op(b"=") {
            return Err(if function_called(&name).is_some() {
                said(&[b"a line gives a name its value - y = ", &name, b"(...): this one begins with the function ", &name])
            } else {
                said(&[b"after ", &name, b" comes = and what it is (", &name, b" = 2): here comes ", &self.here()])
            });
        }
        self.next();
        if function_called(&name).is_some() {
            return Err(said(&[&name, b" is a function's name and cannot be given a value: another name (", &name, b"1, say)"]));
        }
        line.target = self.program.slot(&name);
        self.expression(&mut line.value)?;
        if self.peek().kind == Kind::Range {
            self.next();
            line.range = true;
            self.expression(&mut line.upper)?;
            if self.peek().kind == Kind::Step {
                self.next();
                line.stepped = true;
                self.expression(&mut line.step)?;
            }
        }
        // (A comma after a line's value parts two lines as ; does: "n = 5, d = 2", "x = cos(t), y = sin(t)" - a comma
        //  inside a function's brackets was read there, and no value holds one outside them.)
        if self.peek().kind != Kind::Sep && self.peek().kind != Kind::End && !self.is_op(b",") {
            return Err(said(&[
                b"the line of ",
                &name,
                b" cannot be read at ",
                &self.here(),
                if self.is_op(b"=") { b": one name = one value to a line, or ; between two" } else { b"" },
            ]));
        }
        Ok(())
    }

    fn expression(&mut self, code: &mut Code) -> Result<(), Vec<u8>> {
        self.depth += 1;
        if self.depth > 200 {
            return Err(b"the formula's brackets go too deep".to_vec());
        }
        self.sum(code)?;
        const COMPARE: [(&[u8], Do); 6] = [(b"<", Do::Lt), (b"<=", Do::Le), (b">", Do::Gt), (b">=", Do::Ge), (b"==", Do::Eq), (b"!=", Do::Ne)];
        for (text, op) in COMPARE {
            if self.is_op(text) {
                self.next();
                self.sum(code)?;
                Self::emit(code, op, 0, 0.0);
                break;
            }
        }
        self.depth -= 1;
        Ok(())
    }

    fn sum(&mut self, code: &mut Code) -> Result<(), Vec<u8>> {
        self.product(code)?;
        while self.is_op(b"+") || self.is_op(b"-") {
            let op = if self.next().text == b"+" { Do::Add } else { Do::Sub };
            self.product(code)?;
            Self::emit(code, op, 0, 0.0);
        }
        Ok(())
    }

    /// Whether what comes next begins a value with no sign before it: 2t, 3cos(t), 2(t + 1), (a)(b), k t.
    fn value_follows(&self) -> bool {
        self.peek().kind == Kind::Num || self.peek().kind == Kind::Name || self.is_op(b"(")
    }

    fn product(&mut self, code: &mut Code) -> Result<(), Vec<u8>> {
        self.signed(code)?;
        loop {
            let op = if self.is_op(b"*") {
                Some(Do::Mul)
            } else if self.is_op(b"/") {
                Some(Do::Div)
            } else if self.is_op(b"%") {
                Some(Do::Mod)
            } else {
                None
            };
            if let Some(op) = op {
                self.next();
                self.signed(code)?;
                Self::emit(code, op, 0, 0.0);
            } else if self.value_follows() {
                // written side by side: multiplied
                self.power(code)?;
                Self::emit(code, Do::Mul, 0, 0.0);
            } else {
                return Ok(());
            }
        }
    }

    /// Every road by which the reader calls itself is held to a depth or is a loop: brackets and a function's values
    /// (expression), a chain of - (here), a chain of ^ (power); a chain of + is skipped in a loop. A formula may be 20000
    /// bytes, and "2^2^2^..." of that length ran off the end of the stack before the depth was held.
    fn signed(&mut self, code: &mut Code) -> Result<(), Vec<u8>> {
        while self.is_op(b"+") {
            self.next();
        }
        if self.is_op(b"-") {
            self.next();
            self.depth += 1;
            if self.depth > 200 {
                return Err(b"the formula's signs go too deep".to_vec());
            }
            self.signed(code)?;
            self.depth -= 1;
            Self::emit(code, Do::Neg, 0, 0.0);
            return Ok(());
        }
        self.power(code)
    }

    fn power(&mut self, code: &mut Code) -> Result<(), Vec<u8>> {
        self.value(code)?;
        if self.is_op(b"^") {
            self.next();
            self.depth += 1;
            if self.depth > 200 {
                return Err(b"the formula's powers of powers go too deep".to_vec());
            }
            self.signed(code)?; // 2^-1, and 2^3^2 is 2^(3^2)
            self.depth -= 1;
            Self::emit(code, Do::Pow, 0, 0.0);
        }
        Ok(())
    }

    fn value(&mut self, code: &mut Code) -> Result<(), Vec<u8>> {
        if self.peek().kind == Kind::Num {
            let number = self.next().number;
            Self::emit(code, Do::Num, 0, number);
            return Ok(());
        }
        if self.is_op(b"(") {
            self.next();
            self.expression(code)?;
            if !self.is_op(b")") {
                return Err(said(&[b"a ( is not closed: ) is missing before ", &self.here()]));
            }
            self.next();
            return Ok(());
        }
        if self.peek().kind == Kind::Name {
            let name = self.next().text.clone();
            if let Some(function) = function_called(&name) {
                if !self.is_op(b"(") {
                    return Err(said(&[&name, b" is a function: its value goes in brackets, ", &name, b"(t)"]));
                }
                self.next();
                let mut count: i32 = 0;
                if !self.is_op(b")") {
                    loop {
                        self.expression(code)?;
                        count += 1;
                        if self.is_op(b",") {
                            self.next();
                            continue;
                        }
                        break;
                    }
                }
                if !self.is_op(b")") {
                    return Err(said(&[&name, b"( is not closed: ) is missing before ", &self.here()]));
                }
                self.next();
                let f = &FUNCTIONS[function];
                if count < f.least || count > f.most {
                    let takes = if f.least == f.most { f.least.to_string() } else { format!("{} to {}", f.least, f.most) };
                    return Err(said(&[
                        &name,
                        b" takes ",
                        takes.as_bytes(),
                        if f.most == 1 { b" value" } else { b" values" },
                        b", and is given ",
                        count.to_string().as_bytes(),
                    ]));
                }
                Self::emit(code, Do::Call, function, f64::from(count));
                return Ok(());
            }
            let slot = self.program.slot(&name);
            self.refs.insert(slot);
            if self.is_op(b"(") {
                self.program.called.push(slot); // k(t + 1) is k times it - or a function's name mistyped (called_hint)
            }
            Self::emit(code, Do::Load, slot, 0.0);
            return Ok(());
        }
        Err(if self.peek().kind == Kind::End || self.peek().kind == Kind::Sep {
            b"the formula stops where a value should come".to_vec()
        } else {
            said(&[b"a value should come where '", &self.peek().text, b"' stands"])
        })
    }
}

/// The code worked out over the values; not a number when it leaves nothing.
fn run(values: &[f64], stack: &mut [f64], code: &[Op]) -> f64 {
    let s = stack;
    let mut n = 0usize;
    // Code the reader wrote never reaches under its stack or past it; were it to, the answer is not a number.
    macro_rules! two {
        (|$a:ident, $b:ident| $with:expr) => {{
            if n < 2 {
                return NAN;
            }
            n -= 1;
            let ($a, $b) = (s[n - 1], s[n]);
            s[n - 1] = $with;
        }};
    }
    for op in code {
        match op.code {
            Do::Num | Do::Load => {
                if n >= s.len() {
                    return NAN;
                }
                s[n] = if op.code == Do::Num { op.value } else { values.get(op.arg).copied().unwrap_or(NAN) };
                n += 1;
            }
            Do::Add => two!(|a, b| a + b),
            Do::Sub => two!(|a, b| a - b),
            Do::Mul => two!(|a, b| a * b),
            Do::Div => two!(|a, b| a / b),
            Do::Mod => two!(|a, b| floored_mod(a, b)),
            Do::Pow => two!(|a, b| power(a, b)),
            Do::Neg => {
                if n < 1 {
                    return NAN;
                }
                s[n - 1] = -s[n - 1];
            }
            Do::Lt => two!(|a, b| f64::from(a < b)),
            Do::Le => two!(|a, b| f64::from(a <= b)),
            Do::Gt => two!(|a, b| f64::from(a > b)),
            Do::Ge => two!(|a, b| f64::from(a >= b)),
            Do::Eq => two!(|a, b| f64::from(a == b)),
            Do::Ne => two!(|a, b| f64::from(a != b)),
            Do::Call => {
                let count = op.value as usize;
                if count > n {
                    return NAN;
                }
                n -= count;
                if n >= s.len() {
                    return NAN;
                }
                s[n] = call(op.arg, &s[n..n + count]);
                n += 1;
            }
        }
    }
    if n > 0 { s[n - 1] } else { NAN }
}

/// "a", "a and b", "a, b and c".
fn listed(names: &[&[u8]]) -> Vec<u8> {
    let mut out = Vec::new();
    for (i, name) in names.iter().enumerate() {
        if i > 0 {
            out.extend_from_slice(if i + 1 == names.len() { b" and " } else { b", " });
        }
        out.extend_from_slice(name);
    }
    out
}

impl Program {
    pub fn new() -> Self {
        Program {
            names: Vec::new(),
            values: Vec::new(),
            lines: Vec::new(),
            loops: Vec::new(),
            given: Vec::new(),
            called: Vec::new(),
            stack: Vec::new(),
            along_name: Vec::new(),
            along: None,
            along_line: None,
            x: None,
            y: None,
            r: None,
            theta: None,
            z: None,
            deep: false,
            mode: Mode::None,
            curves: 0,
            equation: Vec::new(),
            box_x_line: None,
            box_y_line: None,
            frame: [-10.0, 10.0, -10.0, 10.0],
        }
    }

    /// For a refusal that says `slots` have no value: when one of them was written straight before a ( - "cosine(4*t)" -
    /// the words that say what that was read as, and the functions there are. Nothing when none was.
    fn called_hint(&self, slots: &[usize]) -> Vec<u8> {
        for slot in slots {
            if self.called.contains(slot) {
                let name = &self.names[*slot];
                let mut hint = said(&[b". (", name, b"(...) is read as ", name, b" times what is in the brackets: ", name, b" is no function - the functions are"]);
                for (f, function) in FUNCTIONS.iter().enumerate() {
                    hint.extend_from_slice(if f == 0 { b" " } else { b", " });
                    hint.extend_from_slice(function.name.as_bytes());
                }
                hint.push(b')');
                return hint;
            }
        }
        Vec::new()
    }

    fn slot(&mut self, name: &[u8]) -> usize {
        if let Some(found) = self.names.iter().position(|known| known == name) {
            return found;
        }
        self.names.push(name.to_vec());
        self.values.push(NAN);
        self.names.len() - 1
    }

    fn run(&mut self, code: &[Op]) -> f64 {
        run(&self.values, &mut self.stack, code)
    }

    fn run_line(&mut self, line: usize, which: fn(&Line) -> &Code) -> f64 {
        run(&self.values, &mut self.stack, which(&self.lines[line]))
    }

    fn set_constants(&mut self) {
        for (i, (_, value)) in CONSTANTS.iter().enumerate() {
            if let Some(slot) = self.values.get_mut(i) {
                *slot = *value;
            }
        }
    }

    fn forget(&mut self) {
        self.names.clear();
        self.called.clear();
        self.values.clear();
        self.lines.clear();
        self.loops.clear();
        self.along_name.clear();
        self.along = None;
        self.along_line = None;
        (self.x, self.y, self.r, self.theta, self.z) = (None, None, None, None, None);
        self.deep = false;
        self.mode = Mode::None;
        self.curves = 0;
    }

    /// Reads `utf8`. The reason in words a person can act on when it does not read; the program then draws nothing.
    pub fn compile(&mut self, utf8: &[u8]) -> Result<(), Vec<u8>> {
        self.forget();
        let words = words(&plain(utf8)?)?;

        for (name, value) in CONSTANTS {
            let slot = self.slot(name.as_bytes());
            self.values[slot] = value;
        }
        self.equation.clear();
        self.box_x_line = None;
        self.box_y_line = None;

        // The lines, and what each reads. (An equation is kept apart from them: it gives no name a value, and is worked out
        // after them all.)
        let mut reads: Vec<BTreeSet<usize>> = Vec::new();
        let mut equation_reads: BTreeSet<usize> = BTreeSet::new();
        let mut lines: Vec<Line> = Vec::new();
        let mut equation_code: Code = Vec::new();
        let read = (|| -> Result<(), Vec<u8>> {
            let mut reader = Reader { program: self, words: &words, at: 0, depth: 0, refs: BTreeSet::new() };
            reader.skip_separators();
            while !reader.at_end() {
                let mut line = Line::default();
                reader.line(&mut line)?;
                if line.equation {
                    if !equation_code.is_empty() {
                        return Err(b"one equation to a formula: this one has two (a line with more than one name before its = is an equation)".to_vec());
                    }
                    equation_code = line.value;
                    equation_reads = reader.refs.clone();
                } else {
                    lines.push(line);
                    reads.push(reader.refs.clone());
                }
                if lines.len() > MOST_LINES {
                    return Err(format!("the formula has more than {MOST_LINES} lines").into_bytes());
                }
                if !reader.at_end() && !reader.skip_separators() {
                    return Err(b"two lines run together: ; or a new line between them".to_vec());
                }
            }
            Ok(())
        })();
        // (What was read before a line that does not read stays, as it always has: the names it gives are still named.)
        self.lines = lines;
        self.equation = equation_code;
        read?;
        if self.lines.is_empty() && self.equation.is_empty() {
            return Err(b"the formula is empty: x = cos(t); y = sin(t) draws a circle, r = cos(4*t) a rose".to_vec());
        }
        let mut deepest = 4;
        for line in &self.lines {
            deepest = deepest.max(line.value.len().max(line.upper.len().max(line.step.len())) + 4);
        }
        deepest = deepest.max(self.equation.len() + 4);
        self.stack = vec![0.0; deepest];

        // An equation is solved for x and y: no name runs, and their ranges are the box it is looked for in.
        let equation = !self.equation.is_empty();
        let (x_slot, y_slot) = if equation { (Some(self.slot(b"x")), Some(self.slot(b"y"))) } else { (None, None) };

        // The ranges: one name runs along the curve, the stepped ones give a curve for each value.
        let mut ranged: BTreeSet<usize> = BTreeSet::new();
        for i in 0..self.lines.len() {
            let (target, range, stepped) = (self.lines[i].target, self.lines[i].range, self.lines[i].stepped);
            let name = self.names[target].clone();
            if !range {
                continue;
            }
            if !ranged.insert(target) {
                return Err(said(&[&name, b" is given a range twice"]));
            }
            if stepped {
                if self.loops.len() >= MOST_LOOPS {
                    return Err(format!("more than {MOST_LOOPS} stepped ranges").into_bytes());
                }
                self.loops.push(Loop { slot: target, first: 0.0, step: 1.0, count: 1 });
            } else if equation {
                if Some(target) == x_slot {
                    self.box_x_line = Some(i);
                } else if Some(target) == y_slot {
                    self.box_y_line = Some(i);
                } else {
                    return Err(said(&[
                        b"nothing runs along an equation: only x and y take a range without a step (the box the equation is looked for in) - ",
                        &name,
                        b" = 1 .. 5 step 1 draws the equation at each value",
                    ]));
                }
            } else if self.along.is_some() {
                return Err(said(&[
                    b"two names run along the curve (",
                    &self.along_name,
                    b" and ",
                    &name,
                    b"): one range without a step, and a step for the other (",
                    &name,
                    b" = 1 .. 5 step 1 draws a curve for each value)",
                ]));
            } else {
                self.along = Some(target);
                self.along_name = name;
                self.along_line = Some(i);
            }
        }

        // What has a value where it is read. The ranged names have theirs everywhere; the others from their line down.
        let mut given: BTreeSet<usize> = (0..CONSTANTS.len()).collect();
        given.extend(ranged.iter().copied());
        if equation {
            // what the equation is solved for: they have a value at every place of the box
            given.extend(x_slot);
            given.extend(y_slot);
        }
        let given_somewhere: BTreeSet<usize> = self.lines.iter().map(|line| line.target).collect();
        let mut unvalued: Vec<usize> = Vec::new(); // read and never given a value, in the order met
        for (i, line) in self.lines.iter().enumerate() {
            for &read in &reads[i] {
                if given.contains(&read) {
                    continue;
                }
                let name = &self.names[read];
                if given_somewhere.contains(&read) {
                    return Err(if read == line.target {
                        said(&[name, b" is worked out from itself: it needs a value on a line above (", name, b" = 1)"])
                    } else {
                        said(&[name, b" is read above the line that gives it a value: the line of ", name, b" goes higher"])
                    });
                }
                if !unvalued.contains(&read) {
                    unvalued.push(read);
                }
            }
            given.insert(line.target);
        }
        if equation {
            let is_xy = |slot: &usize| Some(*slot) == x_slot || Some(*slot) == y_slot;
            let uses_xy = equation_reads.iter().any(is_xy) || reads.iter().any(|read| read.iter().any(is_xy));
            if !uses_xy {
                return Err(b"an equation is solved for x or y, and this one uses neither (x^2 + y^2 = 1)".to_vec());
            }
            for line in &self.lines {
                if is_xy(&line.target) && (!line.range || line.stepped) {
                    let name = &self.names[line.target];
                    return Err(said(&[
                        name,
                        b" is what the equation is solved for: it takes a range without a step (",
                        name,
                        b" = -5 .. 5 - the box the equation is looked for in), not a value",
                    ]));
                }
            }
            // The equation is worked out after every line: it reads what any of them gives.
            for &read in &equation_reads {
                if !given.contains(&read) && !unvalued.contains(&read) {
                    unvalued.push(read);
                }
            }
        }
        if !equation && self.along.is_none() && unvalued.len() == 1 {
            // The one name with no value is the one that runs: 0 to 2 pi.
            self.along = Some(unvalued[0]);
            self.along_name = self.names[unvalued[0]].clone();
            unvalued.clear();
        }
        if !unvalued.is_empty() {
            let names: Vec<&[u8]> = unvalued.iter().map(|slot| self.names[*slot].as_slice()).collect();
            let one = unvalued.len() == 1;
            let first = names[0];
            let mut why = said(&[
                &listed(&names),
                if one { b" has no value" } else { b" have no value" },
                b": give ",
                if one { b"it" } else { b"each" },
                b" one on a line above (",
                first,
                b" = 2)",
            ]);
            if equation {
                why.extend_from_slice(&said(&[b", or a stepped range for the equation at each of its values (", first, b" = -1 .. 1 step 0.5)"]));
            } else if self.along.is_none() {
                why.extend_from_slice(b", or a range to the one that runs along the curve (t = 0 .. 2*pi)");
            }
            why.extend_from_slice(&self.called_hint(&unvalued));
            return Err(why);
        }
        if self.along.is_none() && !equation {
            // A polar curve whose r uses no running name (r = 2; a stepped i in r = i/8): the angle itself runs, 0 to 2 pi.
            let (mut x, mut y, mut r, mut theta) = (false, false, false, false);
            for line in &self.lines {
                let name = self.names[line.target].as_slice();
                x = x || name == b"x";
                y = y || name == b"y";
                r = r || (name == b"r" && !line.range);
                theta = theta || name == b"theta";
            }
            if r && !(x && y) && !theta {
                self.along = Some(self.slot(b"theta"));
                self.along_name = b"theta".to_vec();
            }
        }
        if self.along.is_none() && !equation {
            return Err(b"nothing runs along the curve: use a name that has no value (x = cos(t); y = sin(t)), or give one a range (t = 0 .. 10)".to_vec());
        }

        // A ranged name keeps to its range; a range's ends do not change along the curve, and a stepped one's not from curve
        // to curve.
        let mut moving: BTreeSet<usize> = BTreeSet::new(); // what depends on the running name
        let mut stepping: BTreeSet<usize> = BTreeSet::new(); // and on a stepped one
        for (i, line) in self.lines.iter().enumerate() {
            let name = &self.names[line.target];
            let (mut mover, mut stepper) = (None, None);
            for &read in &reads[i] {
                if Some(read) == self.along || (equation && (Some(read) == x_slot || Some(read) == y_slot)) || moving.contains(&read) {
                    mover = Some(read);
                }
                if self.loops.iter().any(|l| l.slot == read) || stepping.contains(&read) {
                    stepper = Some(read);
                }
            }
            if line.range {
                if let Some(mover) = mover {
                    return Err(said(&[b"the range of ", name, b" uses ", &self.names[mover], b", which changes along the curve: its ends are plain values"]));
                }
                if let (true, Some(stepper)) = (line.stepped, stepper) {
                    return Err(said(&[
                        b"the stepped range of ",
                        name,
                        b" uses ",
                        &self.names[stepper],
                        b", which changes from curve to curve: its ends are plain values",
                    ]));
                }
                continue;
            }
            if ranged.contains(&line.target) || Some(line.target) == self.along {
                return Err(said(&[
                    name,
                    if Some(line.target) == self.along { b" runs along the curve" } else { b" has a range" },
                    b" and cannot be given another value: another name for this line",
                ]));
            }
            if mover.is_some() {
                moving.insert(line.target);
            } else {
                moving.remove(&line.target);
            }
            if stepper.is_some() {
                stepping.insert(line.target);
            } else {
                stepping.remove(&line.target);
            }
        }

        // What is drawn.
        let named = |name: &[u8]| self.names.iter().rposition(|known| known == name);
        (self.x, self.y, self.r, self.theta, self.z) = (named(b"x"), named(b"y"), named(b"r"), named(b"theta"), named(b"z"));
        let somewhere = |slot: Option<usize>| slot.is_some_and(|slot| given_somewhere.contains(&slot));
        let has_x = self.x.is_some() && (somewhere(self.x) || self.x == self.along);
        let has_y = self.y.is_some() && (somewhere(self.y) || self.y == self.along);
        let has_r = somewhere(self.r) && !self.r.is_some_and(|r| ranged.contains(&r));
        if self.theta.is_some() && !somewhere(self.theta) {
            self.theta = None; // read, not given: it is the running name itself, or nothing
        }
        self.mode = if equation {
            Mode::Equation
        } else if has_x && has_y {
            Mode::XY
        } else if has_r {
            Mode::Polar
        } else if has_y {
            Mode::GraphY
        } else if has_x {
            Mode::GraphX
        } else {
            return Err(b"the formula gives nothing to draw: it needs x and y (x = cos(t); y = sin(t)), or r for a polar curve (r = cos(4*t)), or y alone for a graph (y = sin(x))".to_vec());
        };
        // A curve in space: z given by a plain line - not a range (a stepped z is an equation's contours), not the name that
        // runs along the curve (z = 0 .. 1 is its parameter).
        self.deep = self.mode != Mode::Equation && self.z.is_some() && self.z != self.along && somewhere(self.z) && !self.z.is_some_and(|z| ranged.contains(&z));

        // The stepped ranges, worked out once: their ends are plain values.
        self.set_constants();
        if let Some(along) = self.along {
            self.values[along] = NAN;
        }
        let mut curves: usize = 1;
        let mut next_loop = 0;
        for i in 0..self.lines.len() {
            let (target, range, stepped) = (self.lines[i].target, self.lines[i].range, self.lines[i].stepped);
            if !range {
                self.values[target] = self.run_line(i, |line| &line.value);
            } else if stepped {
                let name = self.names[target].clone();
                let first = self.run_line(i, |line| &line.value);
                let last = self.run_line(i, |line| &line.upper);
                let step = self.run_line(i, |line| &line.step);
                let range_said = format!("{} .. {} step {}", number(first), number(last), number(step));
                if !first.is_finite() || !last.is_finite() || !step.is_finite() {
                    return Err(said(&[b"the stepped range of ", &name, b" is not made of numbers (", range_said.as_bytes(), b")"]));
                }
                if step == 0.0 || (last - first) / step < -1.0e-9 {
                    return Err(said(&[
                        b"the stepped range of ",
                        &name,
                        b" (",
                        range_said.as_bytes(),
                        b") never arrives: the step goes ",
                        if step == 0.0 { b"nowhere" } else { b"the other way" },
                    ]));
                }
                let count = ((last - first) / step + 1.0e-9).floor() + 1.0;
                if !(count * curves as f64 <= MOST_CURVES as f64) {
                    return Err(format!("the stepped ranges make more than {MOST_CURVES} curves").into_bytes());
                }
                let l = &mut self.loops[next_loop];
                next_loop += 1;
                l.first = first;
                l.step = step;
                l.count = count as usize;
                curves *= l.count;
                self.values[target] = first;
            }
        }
        self.curves = curves;
        Ok(())
    }

    /// How many curves the formula draws: one, or one for every value of its stepped ranges. 0 before compile.
    pub fn curves(&self) -> usize {
        self.curves
    }

    /// True when the curve is in space: the formula gives z by a plain line.
    pub fn deep(&self) -> bool {
        self.deep
    }

    /// The name that runs along the curve.
    pub fn along(&self) -> &[u8] {
        &self.along_name
    }

    /// True when the formula draws r at an angle.
    pub fn polar(&self) -> bool {
        self.mode == Mode::Polar
    }

    /// True when the formula is an equation in x and y.
    pub fn equation(&self) -> bool {
        self.mode == Mode::Equation
    }

    /// Reads `utf8` as lines worked out from the names in `given`, each of which has a value before the first line (give).
    /// The reason when it does not read: unreadable, a range, a name with no value, a given name given another.
    pub fn compile_values(&mut self, utf8: &[u8], given: &[&[u8]]) -> Result<(), Vec<u8>> {
        self.forget();
        self.given.clear();
        let words = words(&plain(utf8)?)?;
        for (name, value) in CONSTANTS {
            let slot = self.slot(name.as_bytes());
            self.values[slot] = value;
        }
        for name in given {
            let slot = self.slot(name);
            self.given.push(slot);
        }

        let mut reads: Vec<BTreeSet<usize>> = Vec::new();
        let mut lines: Vec<Line> = Vec::new();
        let read = (|| -> Result<(), Vec<u8>> {
            let mut reader = Reader { program: self, words: &words, at: 0, depth: 0, refs: BTreeSet::new() };
            reader.skip_separators();
            while !reader.at_end() {
                let mut line = Line::default();
                reader.line(&mut line)?;
                if line.equation {
                    return Err(b"an equation (a line with more than one name before its =) is what pageItem.kesPlot draws: here every line gives a name its value (size = 12)".to_vec());
                }
                lines.push(line);
                reads.push(reader.refs.clone());
                if lines.len() > MOST_LINES {
                    return Err(format!("the formula has more than {MOST_LINES} lines").into_bytes());
                }
                if !reader.at_end() && !reader.skip_separators() {
                    return Err(b"two lines run together: ; or a new line between them".to_vec());
                }
            }
            Ok(())
        })();
        self.lines = lines;
        read?;
        if self.lines.is_empty() {
            return Err(b"the formula is empty".to_vec());
        }
        let deepest = self.lines.iter().map(|line| line.value.len() + 4).fold(4, usize::max);
        self.stack = vec![0.0; deepest];

        let names = listed(given);
        let mut has: BTreeSet<usize> = (0..CONSTANTS.len()).collect();
        has.extend(self.given.iter().copied());
        for (i, line) in self.lines.iter().enumerate() {
            let name = &self.names[line.target];
            if line.range {
                return Err(said(&[b"a range (", name, b" = a .. b) has no meaning here: nothing runs along a curve - the values come from ", &names]));
            }
            if self.given.contains(&line.target) {
                return Err(said(&[name, b" is given beforehand and cannot be given another value: another name for this line"]));
            }
            for &read in &reads[i] {
                if !has.contains(&read) {
                    let unknown = &self.names[read];
                    return Err(said(&[
                        unknown,
                        b" has no value where it is used: give it one on a line above (",
                        unknown,
                        b" = 2) - the names that have one beforehand are ",
                        &names,
                        &self.called_hint(&[read]),
                    ]));
                }
            }
            has.insert(line.target);
        }
        self.curves = 0;
        Ok(())
    }

    /// The value of the nth name of compile_values' `given`, for the next work.
    pub fn give(&mut self, n: usize, value: f64) {
        if let Some(&slot) = self.given.get(n) {
            self.values[slot] = value;
        }
    }

    /// Every line worked out, from the top.
    pub fn work(&mut self) {
        for (i, (_, value)) in CONSTANTS.iter().enumerate() {
            if !self.given.contains(&i)
                && let Some(slot) = self.values.get_mut(i) {
                    *slot = *value;
                }
        }
        for i in 0..self.lines.len() {
            let target = self.lines[i].target;
            self.values[target] = self.run_line(i, |line| &line.value);
        }
    }

    /// Whether any line reads `name` - so that what is costly to give is worked out only for a formula that asks.
    pub fn uses(&self, name: &[u8]) -> bool {
        let Some(slot) = self.names.iter().rposition(|known| known == name) else {
            return false;
        };
        self.lines.iter().any(|line| [&line.value, &line.upper, &line.step].iter().any(|code| code.iter().any(|op| op.code == Do::Load && op.arg == slot)))
    }

    /// Whether a line gives `name` a value.
    pub fn gives(&self, name: &[u8]) -> bool {
        self.lines.iter().any(|line| self.names[line.target] == name)
    }

    /// The names the lines give values to, each once, in the order they are first given.
    pub fn names(&self) -> Vec<&[u8]> {
        let mut out: Vec<&[u8]> = Vec::new();
        for line in &self.lines {
            let name = self.names[line.target].as_slice();
            if !out.contains(&name) {
                out.push(name);
            }
        }
        out
    }

    /// The value of `name` after work; not a number when no line gives it one.
    pub fn value(&self, name: &[u8]) -> f64 {
        self.names.iter().position(|known| known == name).map_or(NAN, |slot| self.values[slot])
    }

    /// Makes curve `n` (0 to curves() - 1) the one at walks: the stepped names set, the lines worked out once, and where
    /// the running name goes from and to. The reason when the range's ends are not numbers.
    pub fn begin(&mut self, n: usize) -> Result<(f64, f64), Vec<u8>> {
        if self.curves == 0 || n >= self.curves {
            return Err(b"there is no such curve".to_vec());
        }
        self.set_constants();
        let mut n = n;
        for k in (0..self.loops.len()).rev() {
            // the last stepped range turns fastest
            let l = self.loops[k];
            self.values[l.slot] = l.first + l.step * (n % l.count) as f64;
            n /= l.count;
        }
        if let Some(along) = self.along {
            self.values[along] = NAN;
        }
        let mut from = 0.0;
        let mut to = 2.0 * PI;
        for i in 0..self.lines.len() {
            if !self.lines[i].range {
                let target = self.lines[i].target;
                self.values[target] = self.run_line(i, |line| &line.value);
            } else if Some(i) == self.along_line {
                from = self.run_line(i, |line| &line.value);
                to = self.run_line(i, |line| &line.upper);
            }
        }
        if self.mode == Mode::Equation {
            // The box: the ranges of x and y, their ends worked out as the lines now stand - turned when written from the
            // larger end.
            for (axis, (name, box_line)) in [("x", self.box_x_line), ("y", self.box_y_line)].into_iter().enumerate() {
                let (mut low, mut high) = (-10.0, 10.0);
                if let Some(line) = box_line {
                    low = self.run_line(line, |line| &line.value);
                    high = self.run_line(line, |line| &line.upper);
                }
                if !low.is_finite() || !high.is_finite() || low.abs() > WILD || high.abs() > WILD {
                    return Err(format!("the range of {name} is not made of numbers within a thousand million ({} .. {})", number(low), number(high)).into_bytes());
                }
                if low == high {
                    return Err(format!(
                        "the range of {name} goes from {} to {}: nowhere - an equation is looked for in a box that has a width and a height",
                        number(low),
                        number(high)
                    )
                    .into_bytes());
                }
                self.frame[axis * 2] = if high < low { high } else { low };
                self.frame[axis * 2 + 1] = if low < high { high } else { low };
            }
            return Ok((0.0, 1.0));
        }
        if !from.is_finite() || !to.is_finite() || from.abs() > WILD || to.abs() > WILD {
            return Err(said(&[
                b"the range of ",
                &self.along_name,
                if from.is_finite() && to.is_finite() { b" goes past a thousand million (" } else { b" is not made of numbers (" },
                format!("{} .. {})", number(from), number(to)).as_bytes(),
            ]));
        }
        if from == to {
            return Err(said(&[b"the range of ", &self.along_name, format!(" goes from {} to {}: nowhere", number(from), number(to)).as_bytes()]));
        }
        Ok((from, to))
    }

    /// The point at `t` of the curve begin chose, in the formula's own units, y up - written to `x` and `y`. False where
    /// the curve has no point: a value that is not a number, or one past WILD. (An equation has none: no name runs.)
    pub fn at(&mut self, t: f64, x: &mut f64, y: &mut f64) -> bool {
        self.set_constants();
        let Some(along) = self.along else {
            return false; // an equation: no name runs (residual is asked instead)
        };
        self.values[along] = t;
        for i in 0..self.lines.len() {
            if !self.lines[i].range {
                let target = self.lines[i].target;
                self.values[target] = self.run_line(i, |line| &line.value);
            }
        }
        let of = |slot: Option<usize>| slot.map_or(NAN, |slot| self.values[slot]);
        match self.mode {
            Mode::XY => {
                *x = of(self.x);
                *y = of(self.y);
            }
            Mode::Polar => {
                let r = of(self.r);
                let angle = if self.theta.is_some() { of(self.theta) } else { t };
                *x = r * angle.cos();
                *y = r * angle.sin();
            }
            Mode::GraphY => {
                *x = t;
                *y = of(self.y);
            }
            Mode::GraphX => {
                *x = of(self.x);
                *y = t;
            }
            Mode::None | Mode::Equation => return false,
        }
        x.abs() <= WILD && y.abs() <= WILD // NaN fails both
    }

    /// The point at `t` in space: as at, and z - 0 for a formula that is not deep. False where the curve has no point (z
    /// too: not a number, or past WILD).
    pub fn at3(&mut self, t: f64, x: &mut f64, y: &mut f64, z: &mut f64) -> bool {
        *z = 0.0;
        if !self.at(t, x, y) {
            return false;
        }
        if !self.deep {
            return true;
        }
        *z = self.z.map_or(NAN, |slot| self.values[slot]);
        z.abs() <= WILD // NaN fails
    }

    /// The box the equation is looked for in, for the curve begin chose: left, right, bottom, top - the ranges of x and y,
    /// -10 .. 10 for one with none.
    pub fn frame(&self) -> [f64; 4] {
        self.frame
    }

    /// The equation's left side minus its right at (x, y), for the curve begin chose: 0 where it holds - not a number
    /// where a side has no value, or is past WILD.
    pub fn residual(&mut self, x: f64, y: f64) -> f64 {
        if self.mode != Mode::Equation {
            return NAN;
        }
        self.set_constants();
        if let (Some(x_slot), Some(y_slot)) = (self.x, self.y) {
            self.values[x_slot] = x;
            self.values[y_slot] = y;
        }
        for i in 0..self.lines.len() {
            if !self.lines[i].range {
                let target = self.lines[i].target;
                self.values[target] = self.run_line(i, |line| &line.value);
            }
        }
        let differs = {
            let code = std::mem::take(&mut self.equation);
            let differs = self.run(&code);
            self.equation = code;
            differs
        };
        if differs.abs() <= WILD { differs } else { NAN } // (not a number stays one)
    }
}


#[cfg(test)]
mod squares {
    use super::*;

    /// A square is the product: x^2 and pow(x, 2) alike - where Windows' pow gives another last digit (31539.032203152077
    /// squared: pow 994710552.3114638, the product 994710552.3114637) - and any other power is still pow's.
    #[test]
    fn a_square_is_the_product_and_other_powers_pow() {
        let x = 31539.032203152077f64;
        let product = x * x;
        for equation in [&b"x^2 = 0"[..], &b"pow(x, 2) = 0"[..], &b"x^(1 + 1) = 0"[..]] {
            let mut p = Program::new();
            p.compile(equation).unwrap();
            p.begin(0).unwrap();
            assert_eq!(p.residual(x, 0.0).to_bits(), product.to_bits(), "{}", String::from_utf8_lossy(equation));
        }
        let mut p = Program::new();
        p.compile(b"x^3 = 0; x = -2000 .. 2000").unwrap();
        p.begin(0).unwrap();
        let y = 999.0001f64;
        assert_eq!(p.residual(y, 0.0).to_bits(), y.powf(3.0).to_bits());
        // the special values: a product gives what pow gives
        for v in [0.0f64, -0.0, 1.0, -1.0, f64::INFINITY, f64::NEG_INFINITY, f64::MIN_POSITIVE, 5e-324, 1e154, 1.4e154, f64::MAX] {
            let (p2, m2) = (v.powf(2.0), power(v, 2.0));
            assert_eq!(p2.to_bits(), m2.to_bits(), "{v:e}");
        }
        assert!(power(f64::NAN, 2.0).is_nan());
    }
}
