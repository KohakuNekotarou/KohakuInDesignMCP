/* kid_repeat.h - the C entry points of Repeat Last Action's rules (rust/kid-repeat, in kohaku_idmcp.lib).

   The UI plug-in's KIDMCPUIRepeatRules.cpp is the one caller, and its header says what each rule is for.

   A LIST COMES BACK as an answer's two lists, after whatever the question's own numbers are:
     held seals   whole numbers: how many, and for each: the action's id, its document, undo steps, redo steps
                  texts: each one's top step
     records      whole numbers: how many, and for each: its kind, action id, document, style UID, style kind, 1 when it
                  was done on a selection
                  texts: for each, its style key and its name */

#ifndef KID_REPEAT_H
#define KID_REPEAT_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidRepeatSeal
{
	uint64_t       doc;
	int32_t        undo;
	int32_t        redo;
	const uint8_t* top;
	size_t         top_size;
} KidRepeatSeal;

typedef struct KidRepeatBefore
{
	int32_t       id;
	KidRepeatSeal seal;
} KidRepeatBefore;

typedef struct KidRepeatRecord
{
	int32_t        kind;
	int32_t        action_id;
	uint64_t       db;
	uint32_t       style_uid;
	int32_t        style_kind;
	int            on_a_selection;
	const uint8_t* style_key;
	size_t         style_key_size;
	const uint8_t* name;
	size_t         name_size;
} KidRepeatRecord;

/* What an action just done is judged with. */
typedef struct KidRepeatJudged
{
	int            widget_given, script_active, own_call_on_main_thread, named, changed_nothing;
	const uint8_t* area;
	size_t         area_size;
	const int32_t* refused;
	size_t         refused_count;
	const int32_t* allowed_from_panel;
	size_t         allowed_from_panel_count;
	int32_t        own_band_lo, own_band_hi, model_band_lo, model_band_hi;
} KidRepeatJudged;

int         kid_repeat_is_mined(int32_t id);
/* A text that stands for as long as the program runs; "?" for a number that is no verdict. */
const char* kid_repeat_verdict_words(int verdict);
int         kid_repeat_changed_the_document(const KidRepeatSeal* before, const KidRepeatSeal* after);
int         kid_repeat_is_typing_or_moving_about(int32_t id, const uint8_t* area, size_t size);
int         kid_repeat_made_for_the_menu_bar(const uint8_t* area, size_t size);
/* The verdict's number (KIDMCPUIRepeatRules::Verdict); -1 when there is none to give - the caller then records nothing. */
int         kid_repeat_judge(int32_t id, const KidRepeatJudged* asked);

/* The answer: the held seals, seal for id the newest of them. */
KidAnswer* kid_repeat_push_before(const KidRepeatBefore* befores, size_t count, int32_t id, const KidRepeatSeal* seal);
/* The answer: whole number 0 is 1 when a seal was held for id; then that seal (document, undo steps, redo steps; text 0
   its top step) - zeros and an empty text when none was; then the held seals as they now are. */
KidAnswer* kid_repeat_take_before(const KidRepeatBefore* befores, size_t count, int32_t id);

/* Text 0: a menu item's words as a person reads them. */
KidAnswer* kid_repeat_clean_name(const uint8_t* utf8, size_t size);

int        kid_repeat_note_clear(int mask, int strand);

/* The answer: the records, `record` first. */
KidAnswer* kid_repeat_remember(const KidRepeatRecord* records, size_t count, const KidRepeatRecord* record, size_t most);
/* The answer: whole number 0 is 1 when any record was taken out (changed); then the records. */
KidAnswer* kid_repeat_merge_same_styles(const KidRepeatRecord* records, size_t count);
KidAnswer* kid_repeat_forget_document(const KidRepeatRecord* records, size_t count, uint64_t db);

/* Text 0: a style's full path as a person reads it. */
KidAnswer* kid_repeat_shown_path(const uint8_t* path, size_t size);
int        kid_repeat_may_do_again(int on_a_selection, int selection_now);
/* The index of the record a slot showed, of `shown` records; -1 when it showed nothing. */
ptrdiff_t  kid_repeat_in_slot(size_t shown, int32_t slot);
/* Text 0: a style's words. */
KidAnswer* kid_repeat_style_words(int32_t style_kind, const uint8_t* name, size_t size);
/* Text 0: the key a window's row shows. The contexts and the keys are spans of one pool. */
KidAnswer* kid_repeat_shown_shortcut(const KidSpan* contexts, size_t context_count, const KidSpan* keys, size_t key_count, const uint8_t* pool, size_t pool_size);

#ifdef __cplusplus
}
#endif

#endif /* KID_REPEAT_H */
