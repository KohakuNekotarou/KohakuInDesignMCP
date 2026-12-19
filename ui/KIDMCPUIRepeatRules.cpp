//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign UI (KIDMCPUI) - Repeat Last Action's rules. See KIDMCPUIRepeatRules.h.
//
//  THE RULES ARE THE RUST PART'S (rust/kid-repeat; 2026-11-24): this file hands every question on through
//   rust/include/kid/kid_repeat.h - a text as a pointer and a length, a list of records or of held seals as an array going
//   in and as an answer's two lists coming back. It is the one thing of Rust's the UI half asks (the model half's
//   source/KIDMCPRust.h reads the answers).
//  WHEN THE RULES CANNOT BE ASKED (a fault of the Rust part) NOTHING IS RECORDED AND NOTHING IS LOST: the verdict is
//   kNoVerdict, a list stays as it was, a text stays as it was given.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPUIRepeatRules.h"
#include "KIDMCPRust.h"
#include "kid/kid_repeat.h"

namespace
{

using namespace KIDMCPUIRepeatRules;

KidRepeatSeal Given(const HistorySeal& seal)
{
	KidRepeatSeal out;
	out.doc = static_cast<uint64_t>(seal.fDoc);
	out.undo = seal.fUndo;
	out.redo = seal.fRedo;
	out.top = KIDMCPRust::Bytes(seal.fTop);
	out.top_size = seal.fTop.size();
	return out;
}

/** The held seals as the array the Rust part takes - pointing into `befores`, which must stand while it is used. */
std::vector<KidRepeatBefore> Given(const std::vector<Before>& befores)
{
	std::vector<KidRepeatBefore> out(befores.size());
	for (size_t i = 0; i < befores.size(); ++i)
	{
		out[i].id = befores[i].fId;
		out[i].seal = Given(befores[i].fSeal);
	}
	return out;
}

KidRepeatRecord Given(const Record& r)
{
	KidRepeatRecord out;
	out.kind = r.fKind;
	out.action_id = r.fActionId;
	out.db = static_cast<uint64_t>(r.fDb);
	out.style_uid = r.fStyleUid;
	out.style_kind = r.fStyleKind;
	out.on_a_selection = r.fOnASelection ? 1 : 0;
	out.style_key = KIDMCPRust::Bytes(r.fStyleKey);
	out.style_key_size = r.fStyleKey.size();
	out.name = KIDMCPRust::Bytes(r.fName);
	out.name_size = r.fName.size();
	return out;
}

/** The records as the array the Rust part takes - pointing into `records`, which must stand while it is used. */
std::vector<KidRepeatRecord> Given(const std::vector<Record>& records)
{
	std::vector<KidRepeatRecord> out(records.size());
	for (size_t i = 0; i < records.size(); ++i)
		out[i] = Given(records[i]);
	return out;
}

template <class T>
const T* Front(const std::vector<T>& items)
{
	return items.empty() ? nullptr : &items[0];
}

/** How many entries an answer says follow - never more than it has numbers left for. */
size_t NextCount(KIDMCPRust::Answer& answer)
{
	const int64_t said = answer.NextInt();
	const size_t most = answer.IntsLeft();
	return said <= 0 ? 0 : (static_cast<uint64_t>(said) < most ? static_cast<size_t>(said) : most);
}

void TakeSeal(KIDMCPRust::Answer& answer, HistorySeal& seal)
{
	seal.fDoc = static_cast<std::uintptr_t>(answer.NextInt());
	seal.fUndo = answer.NextInt32();
	seal.fRedo = answer.NextInt32();
	seal.fTop = answer.NextText();
}

void TakeBefores(KIDMCPRust::Answer& answer, std::vector<Before>& befores)
{
	std::vector<Before> taken;
	for (size_t n = NextCount(answer); n > 0; --n)
	{
		Before b;
		b.fId = answer.NextInt32();
		TakeSeal(answer, b.fSeal);
		taken.push_back(b);
	}
	befores.swap(taken);
}

void TakeRecords(KIDMCPRust::Answer& answer, std::vector<Record>& records)
{
	std::vector<Record> taken;
	for (size_t n = NextCount(answer); n > 0; --n)
	{
		Record r;
		r.fKind = answer.NextInt32();
		r.fActionId = answer.NextInt32();
		r.fDb = static_cast<std::uintptr_t>(answer.NextInt());
		r.fStyleUid = static_cast<std::uint32_t>(answer.NextInt());
		r.fStyleKind = answer.NextInt32();
		r.fOnASelection = answer.NextFlag();
		r.fStyleKey = answer.NextText();
		r.fName = answer.NextText();
		taken.push_back(r);
	}
	records.swap(taken);
}

/** Text 0 of an answer; `otherwise` when the answer is a "no". */
std::string TextOr(KidAnswer* given, const std::string& otherwise)
{
	const KIDMCPRust::Answer answer(given);
	return answer.Ok() ? answer.Text(0) : otherwise;
}

}	// anonymous namespace


namespace KIDMCPUIRepeatRules
{

bool IsMinedAction(std::int32_t id)
{
	return ::kid_repeat_is_mined(id) != 0;
}

const char* VerdictWords(Verdict v)
{
	return ::kid_repeat_verdict_words(static_cast<int>(v));
}

bool ChangedTheDocument(const HistorySeal& before, const HistorySeal& after)
{
	const KidRepeatSeal a = Given(before), b = Given(after);
	return ::kid_repeat_changed_the_document(&a, &b) != 0;
}

void PushBefore(std::vector<Before>& befores, std::int32_t id, const HistorySeal& seal)
{
	const std::vector<KidRepeatBefore> held = Given(befores);
	const KidRepeatSeal given = Given(seal);
	KIDMCPRust::Answer answer(::kid_repeat_push_before(Front(held), held.size(), id, &given));
	if (answer.Ok())
		TakeBefores(answer, befores);
}

bool TakeBefore(std::vector<Before>& befores, std::int32_t id, HistorySeal& seal)
{
	const std::vector<KidRepeatBefore> held = Given(befores);
	KIDMCPRust::Answer answer(::kid_repeat_take_before(Front(held), held.size(), id));
	if (!answer.Ok() || !answer.NextFlag())
		return false;
	TakeSeal(answer, seal);
	TakeBefores(answer, befores);
	return true;
}

bool IsTypingOrMovingAbout(std::int32_t id, const std::string& area)
{
	return ::kid_repeat_is_typing_or_moving_about(id, KIDMCPRust::Bytes(area), area.size()) != 0;
}

bool MadeForTheMenuBar(const std::string& area)
{
	return ::kid_repeat_made_for_the_menu_bar(KIDMCPRust::Bytes(area), area.size()) != 0;
}

Verdict Judge(std::int32_t id, const Context& c, const std::vector<std::int32_t>& refused,
	const std::vector<std::int32_t>& allowedFromPanel, std::int32_t ownBandLo, std::int32_t ownBandHi, std::int32_t modelBandLo,
	std::int32_t modelBandHi)
{
	KidRepeatJudged asked;
	asked.widget_given = c.fWidgetGiven ? 1 : 0;
	asked.script_active = c.fScriptActive ? 1 : 0;
	asked.own_call_on_main_thread = c.fOwnCallOnMainThread ? 1 : 0;
	asked.named = c.fNamed ? 1 : 0;
	asked.changed_nothing = c.fChangedNothing ? 1 : 0;
	asked.area = KIDMCPRust::Bytes(c.fArea);
	asked.area_size = c.fArea.size();
	asked.refused = Front(refused);
	asked.refused_count = refused.size();
	asked.allowed_from_panel = Front(allowedFromPanel);
	asked.allowed_from_panel_count = allowedFromPanel.size();
	asked.own_band_lo = ownBandLo;
	asked.own_band_hi = ownBandHi;
	asked.model_band_lo = modelBandLo;
	asked.model_band_hi = modelBandHi;
	const int verdict = ::kid_repeat_judge(id, &asked);
	return (verdict >= kRecorded && verdict <= kChangedNothing) ? static_cast<Verdict>(verdict) : kNoVerdict;
}

bool MayDoAgain(const Record& r, bool selectionNow)
{
	return ::kid_repeat_may_do_again(r.fOnASelection ? 1 : 0, selectionNow ? 1 : 0) != 0;
}

bool ForgetDocument(std::vector<Record>& recent, std::uintptr_t db)
{
	const std::vector<KidRepeatRecord> given = Given(recent);
	KIDMCPRust::Answer answer(::kid_repeat_forget_document(Front(given), given.size(), static_cast<uint64_t>(db)));
	if (!answer.Ok())
		return false;
	const bool changed = answer.NextFlag();
	TakeRecords(answer, recent);
	return changed;
}

bool MergeSameStyles(std::vector<Record>& recent)
{
	const std::vector<KidRepeatRecord> given = Given(recent);
	KIDMCPRust::Answer answer(::kid_repeat_merge_same_styles(Front(given), given.size()));
	if (!answer.Ok())
		return false;
	const bool merged = answer.NextFlag();
	TakeRecords(answer, recent);
	return merged;
}

std::string ShownPath(const std::string& path)
{
	return TextOr(::kid_repeat_shown_path(KIDMCPRust::Bytes(path), path.size()), path);
}

const Record* InSlot(const std::vector<Record>& shown, std::int32_t slot)
{
	const ptrdiff_t at = ::kid_repeat_in_slot(shown.size(), slot);
	return (at >= 0 && static_cast<size_t>(at) < shown.size()) ? &shown[static_cast<size_t>(at)] : nullptr;
}

std::string CleanName(const std::string& utf8)
{
	return TextOr(::kid_repeat_clean_name(KIDMCPRust::Bytes(utf8), utf8.size()), utf8);
}

void Remember(std::vector<Record>& recent, const Record& r, std::size_t most)
{
	const std::vector<KidRepeatRecord> given = Given(recent);
	const KidRepeatRecord record = Given(r);
	KIDMCPRust::Answer answer(::kid_repeat_remember(Front(given), given.size(), &record, most));
	if (answer.Ok())
		TakeRecords(answer, recent);
}

std::string StyleWords(std::int32_t styleKind, const std::string& styleName)
{
	return TextOr(::kid_repeat_style_words(styleKind, KIDMCPRust::Bytes(styleName), styleName.size()), styleName);
}

std::string ShownShortcut(const std::vector<std::string>& contexts, const std::vector<std::string>& keys)
{
	KIDMCPRust::Strings pool;
	for (size_t i = 0; i < contexts.size(); ++i)
		pool.Add(contexts[i]);
	for (size_t i = 0; i < keys.size(); ++i)
		pool.Add(keys[i]);
	const KidSpan* const spans = pool.Spans();
	return TextOr(::kid_repeat_shown_shortcut(spans, contexts.size(), spans == nullptr ? nullptr : spans + contexts.size(), keys.size(), pool.Pool(), pool.PoolSize()),
				  std::string());
}

void NoteClear(PendingClear& p, int strand)
{
	p.fMask = ::kid_repeat_note_clear(p.fMask, strand);
}

// (The two below let go of what this side holds: nothing to ask.)
void ActionHeard(PendingClear& p)
{
	p.fMask = 0;
}

int TakeClear(PendingClear& p)
{
	const int mask = p.fMask;
	p.fMask = 0;
	return mask;
}

}

// End, KIDMCPUIRepeatRules.cpp.
