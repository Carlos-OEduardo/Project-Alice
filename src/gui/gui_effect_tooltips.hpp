#pragma once

namespace ui {

void effect_description(sys::state& state, text::layout_base& layout, dcon::effect_key k, int32_t primary_slot, int32_t this_slot,
		int32_t from_slot, uint32_t r_lo, uint32_t r_hi);

// For an effect that is not about to happen: its lots can not be told yet
void possible_effect_description(sys::state& state, text::layout_base& layout, dcon::effect_key k, int32_t primary_slot, int32_t this_slot,
		int32_t from_slot, uint32_t r_lo, uint32_t r_hi);

// For an effect that has already happened. Writes nothing and returns false when there is nothing in it for the player to know
bool past_effect_description(sys::state& state, text::layout_base& layout, dcon::effect_key k, int32_t primary_slot, int32_t this_slot,
		int32_t from_slot, uint32_t r_lo, uint32_t r_hi);

} // namespace ui
