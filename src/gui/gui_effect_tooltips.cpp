#include "gui_effect_tooltips.hpp"
#include <algorithm>
#include <iterator>
#include <string>
#include <vector>
#include "dcon_generated.hpp"
#include "demographics.hpp"
#include "gui_event.hpp"
#include "gui_modifier_tooltips.hpp"
#include "gui_trigger_tooltips.hpp"
#include "prng.hpp"
#include "province_templates.hpp"
#include "script_constants.hpp"
#include "effects.hpp"
#include "system_state.hpp"
#include "text.hpp"
#include "triggers.hpp"

namespace ui {

namespace effect_tooltip {

inline constexpr int32_t indentation_amount = 15;

#define EFFECT_DISPLAY_PARAMS                                                                                                    \
	sys::state &ws, uint16_t const *tval, text::layout_base &layout, int32_t primary_slot, int32_t this_slot, int32_t from_slot,   \
			uint32_t r_lo, uint32_t r_hi, int32_t indentation

//
// The words of the effects
//

struct plain_words {
	std::string_view key;
	std::string_view text;
};

// Some of the texts of the effects read like the commands of a script. These say the same thing in plain words
inline constexpr plain_words plain_effect_words[] = {
	{ "add_cb_reversed_months", "$text$ gets a $name$ casus belli against $nation$ until $date$" },
	{ "add_cb_reversed_no_months", "$text$ gets a $name$ casus belli against $nation$" },
	{ "add_core_to", "Gets a core on" },
	{ "add_crime", "New crime: $text$" },
	{ "add_relative_income", "of its daily income to the treasury" },
	{ "add_to_treasury", "to the treasury" },
	{ "add_x_core", "Becomes a $adj$ core" },
	{ "alice_remove_accepted_culture", "$text$ is no longer an accepted culture" },
	{ "annex_effect", "Annexes $text$" },
	{ "assimilate_pop", "Their culture becomes $text$" },
	{ "assimilate_province", "The culture of all its POPs becomes $text$" },
	{ "att_call_allies_effect", "Calls its allies to war" },
	{ "att_truce_with", "Truce with $text$ until $y$" },
	{ "become_vassal", "Makes $text$ a vassal" },
	{ "blank_loyalty", "Loyalty to the $text$ party:" },
	{ "build_factory_in_capital", "$text$ built in the capital state" },
	{ "change_name_to", "New name: $text$" },
	{ "change_national_value", "The national value becomes $text$" },
	{ "change_pname_to", "New name of the $x$ party: $text$" },
	{ "change_pop_type", "They become $text$" },
	{ "change_pposition_to", "New position of the $x$ party: $text$" },
	{ "change_province_controller", "Is occupied by $text$" },
	{ "change_province_owner", "Is ceded to $text$" },
	{ "change_rgo_production_to", "Now produces $text$" },
	{ "change_rpname_to", "New name of the ruling party: $text$" },
	{ "change_rpposition_to", "New position of the ruling party: $text$" },
	{ "change_ruling_party", "New ruling party: $text$" },
	{ "change_state_controller", "Is occupied by $text$" },
	{ "change_state_name_to", "New name of the state: $text$" },
	{ "change_state_owner", "Is ceded to $text$" },
	{ "consciousness", "Consciousness:" },
	{ "core_return", "$text$ gets its core provinces back" },
	{ "crisis_temperature_plain", "Crisis temperature:" },
	{ "declare_war_on", "Declares war on $text$" },
	{ "diplomatic_influence_with", "Influence over $text$:" },
	{ "disable_blank", "Loses $text$" },
	{ "e_annex_null", "Loses all its provinces" },
	{ "e_kill_leader", "Death of" },
	{ "enable_blank", "Gets $text$" },
	{ "enable_canal", "The $name$ opens" },
	{ "enable_ideology", "The $text$ ideology appears" },
	{ "enable_invention", "New invention: $text$" },
	{ "enable_technology", "New technology: $text$" },
	{ "end_alliance", "The alliance with $text$ ends" },
	{ "end_war_with", "The war with $text$ ends" },
	{ "ett_change_pop_terrain_to", "The terrain changes to $text$" },
	{ "ett_change_province_terrain_to", "The terrain changes to $text$" },
	{ "event_fires", "Event: $text$" },
	{ "flashpoint_tension_label", "Flashpoint tension:" },
	{ "fort_level", "Fort level:" },
	{ "from_nation", "the other country" },
	{ "from_nation_culture", "the primary culture of the other country" },
	{ "get_access_with", "Gets military access to $text$" },
	{ "hold_election", "An election is held" },
	{ "infamy", "Infamy:" },
	{ "leadership_points", "Leadership points:" },
	{ "life_rating", "Life rating:" },
	{ "literacy", "Literacy:" },
	{ "lose_access_with", "Loses military access to $text$" },
	{ "make_alliance", "Becomes an ally of $text$" },
	{ "make_province_religion", "The population converts to $text$" },
	{ "masquerade_as_nation", "Takes the name and the flag of" },
	{ "militancy", "Militancy:" },
	{ "military_war_exhaustion", "War exhaustion:" },
	{ "move_capital_to", "The capital moves to" },
	{ "move_pop_to", "They move to $text$" },
	{ "naval_base_level", "Naval base level:" },
	{ "o_add_modifier", "Gets $text$" },
	{ "o_add_modifier_until", "Gets $text$ until $date$" },
	{ "o_add_to_treasury", "to the treasury" },
	{ "o_relations_with", "Relations with $text$:" },
	{ "of_type", "Rebels: $text$" },
	{ "owner_primary_culture", "the primary culture of the country" },
	{ "perform_nationalization", "All foreign investments are nationalized" },
	{ "player_control_change", "You go on playing as $text$" },
	{ "plurality", "Plurality:" },
	{ "pop_savings", "Savings:" },
	{ "pop_size", "Population:" },
	{ "prestige", "Prestige:" },
	{ "province_is_renamed", "is renamed $text$" },
	{ "railroad_level", "Railroad level:" },
	{ "relations_with", "Relations with $text$:" },
	{ "release_as_independent", "$text$ becomes an independent nation" },
	{ "release_as_vassal", "Releases $text$ as a vassal" },
	{ "remove_cb", "$text$ loses its $name$ casus belli against $nation$" },
	{ "remove_cb_reversed", "Loses its $name$ casus belli against $text$" },
	{ "remove_core_from", "Loses its core on" },
	{ "remove_crime", "The crime is put down" },
	{ "remove_econ_reforms", "Loses $value$ economic reforms" },
	{ "remove_mil_reforms", "Loses $value$ military reforms" },
	{ "remove_nat_mod", "$text$ ends" },
	{ "remove_prov_mod", "$text$ ends" },
	{ "remove_x_core", "Is no longer a $adj$ core" },
	{ "research_points", "Research points:" },
	{ "rgo_size", "Size of its farms and mines:" },
	{ "scaled_ideology", " among the $text$ POPs" },
	{ "scaled_support", " among the supporters of $text$" },
	{ "scaled_unemployment", " among the unemployed" },
	{ "stockpile_of", "$text$ in the national stockpile:" },
	{ "support_for_blank", "Support for $text$:" },
	{ "this_nation", "this country" },
	{ "this_nation_culture", "the primary culture of this country" },
	{ "trigger_every_revolt", "The rebels rise up" },
	{ "uh_support_for_blank", "$text$ share of the upper house:" },
	{ "where_culture_is", "Culture: $text$" },
	{ "where_ideology_is", "Ideology: $text$" },
	{ "where_religion_is", "Religion: $text$" },
	{ "years_of_research", "years of research" },
};

std::string_view find_plain_words(std::string_view key) {
	for(auto const& w : plain_effect_words) {
		if(w.key == key)
			return w.text;
	}
	return std::string_view{};
}

std::string effect_words(sys::state& ws, std::string_view key) {
	auto const plain = find_plain_words(key);
	return plain.empty() ? text::produce_simple_string(ws, key) : std::string(plain);
}

void effect_text(sys::state& ws, text::layout_base& layout, text::layout_box& box, std::string_view key,
		text::substitution_map const& m = text::substitution_map{}) {
	if(auto const plain = find_plain_words(key); !plain.empty())
		text::add_unparsed_text_to_layout_box(ws, layout, box, plain, m);
	else
		text::localised_format_box(ws, layout, box, key, m);
}

// The event that an effect brings about, with the days that it takes when it does not come at once
void event_text(sys::state& ws, text::layout_base& layout, text::layout_box& box, uint16_t const* tval, text::substitution_map const& m) {
	effect_text(ws, layout, box, "event_fires", m);
	if(effect::get_effect_non_scope_payload_size(tval) == 2) {
		auto const days = int32_t(tval[2]);
		if(days > 0)
			text::add_to_layout_box(ws, layout, box, days == 1 ? std::string(" (in 1 day)") : " (in " + std::to_string(days) + " days)");
	}
}

// The nation that an effect is applied to, for the texts that also name another one
void add_target_nation_to_map(text::substitution_map& map, int32_t primary_slot) {
	if(primary_slot != -1)
		text::add_to_substitution_map(map, text::variable_type::nation, trigger::to_nation(primary_slot));
	else
		text::add_to_substitution_map(map, text::variable_type::nation, std::string_view("them"));
}

void add_adj_this_to_map(sys::state& ws, text::substitution_map& map, dcon::nation_id n) {
	static std::string this_nation = effect_words(ws, "this_nation");
	if(n)
		text::add_to_substitution_map(map, text::variable_type::adj, text::get_adjective(ws, n));
	else
		text::add_to_substitution_map(map, text::variable_type::adj, std::string_view{ this_nation });
}
void add_adj_this_to_map(sys::state& ws, text::substitution_map& map, dcon::province_id p) {
	static std::string this_nation = effect_words(ws, "this_nation");
	if(auto n = ws.world.province_get_nation_from_province_ownership(p); n)
		text::add_to_substitution_map(map, text::variable_type::adj, text::get_adjective(ws, n));
	else
		text::add_to_substitution_map(map, text::variable_type::adj, std::string_view{ this_nation });
}
void add_adj_this_to_map(sys::state& ws, text::substitution_map& map, dcon::state_instance_id p) {
	static std::string this_nation = effect_words(ws, "this_nation");
	if(auto n = ws.world.state_instance_get_nation_from_state_ownership(p); n)
		text::add_to_substitution_map(map, text::variable_type::adj, text::get_adjective(ws, n));
	else
		text::add_to_substitution_map(map, text::variable_type::adj, std::string_view{ this_nation });
}
void add_adj_this_to_map(sys::state& ws, text::substitution_map& map, dcon::pop_id p) {
	static std::string this_nation = effect_words(ws, "this_nation");
	if(auto n = nations::owner_of_pop(ws, p); n)
		text::add_to_substitution_map(map, text::variable_type::adj, text::get_adjective(ws, n));
	else
		text::add_to_substitution_map(map, text::variable_type::adj, std::string_view{ this_nation });
}
void add_adj_from_to_map(sys::state& ws, text::substitution_map& map, dcon::rebel_faction_id p) {
	static std::string this_nation = effect_words(ws, "from_nation");
	auto fp = fatten(ws.world, p);
	if(auto n = fp.get_defection_target().get_nation_from_identity_holder(); n)
		text::add_to_substitution_map(map, text::variable_type::adj, text::get_adjective(ws, n));
	else
		text::add_to_substitution_map(map, text::variable_type::adj, std::string_view{ this_nation });
}
void add_adj_from_to_map(sys::state& ws, text::substitution_map& map, dcon::nation_id n) {
	static std::string this_nation = effect_words(ws, "from_nation");
	if(n)
		text::add_to_substitution_map(map, text::variable_type::adj, text::get_adjective(ws, n));
	else
		text::add_to_substitution_map(map, text::variable_type::adj, std::string_view{ this_nation });
}
void add_adj_from_to_map(sys::state& ws, text::substitution_map& map, dcon::province_id p) {
	static std::string this_nation = effect_words(ws, "from_nation");
	if(auto n = ws.world.province_get_nation_from_province_ownership(p); n)
		text::add_to_substitution_map(map, text::variable_type::adj, text::get_adjective(ws, n));
	else
		text::add_to_substitution_map(map, text::variable_type::adj, std::string_view{ this_nation });
}

void display_value(int64_t value, bool positive_is_green, sys::state& ws, text::layout_base& layout, text::layout_box& box) {

	if(value >= 0)
		text::add_to_layout_box(ws, layout, box, "+", positive_is_green ? text::text_color::green : text::text_color::red,
				std::monostate{});

	if(positive_is_green)
		text::add_to_layout_box(ws, layout, box, value, value >= 0 ? text::text_color::green : text::text_color::red);
	else
		text::add_to_layout_box(ws, layout, box, value, value >= 0 ? text::text_color::red : text::text_color::green);

	text::add_space_to_layout_box(ws, layout, box);
}
void display_value(text::fp_currency value, bool positive_is_green, sys::state& ws, text::layout_base& layout,
		text::layout_box& box) {

	if(value.value >= 0)
		text::add_to_layout_box(ws, layout, box, "+", positive_is_green ? text::text_color::green : text::text_color::red,
				std::monostate{});

	if(positive_is_green)
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::green : text::text_color::red);
	else
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::red : text::text_color::green);

	text::add_space_to_layout_box(ws, layout, box);
}
void display_value(text::fp_percentage value, bool positive_is_green, sys::state& ws, text::layout_base& layout,
		text::layout_box& box) {

	if(value.value >= 0)
		text::add_to_layout_box(ws, layout, box, "+", positive_is_green ? text::text_color::green : text::text_color::red,
				std::monostate{});

	if(positive_is_green)
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::green : text::text_color::red);
	else
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::red : text::text_color::green);

	text::add_space_to_layout_box(ws, layout, box);
}
void display_value(text::fp_one_place value, bool positive_is_green, sys::state& ws, text::layout_base& layout,
		text::layout_box& box) {

	if(value.value >= 0)
		text::add_to_layout_box(ws, layout, box, "+", positive_is_green ? text::text_color::green : text::text_color::red,
				std::monostate{});

	if(positive_is_green)
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::green : text::text_color::red);
	else
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::red : text::text_color::green);

	text::add_space_to_layout_box(ws, layout, box);
}
void display_value(text::fp_two_places value, bool positive_is_green, sys::state& ws, text::layout_base& layout,
		text::layout_box& box) {

	if(value.value >= 0)
		text::add_to_layout_box(ws, layout, box, "+", positive_is_green ? text::text_color::green : text::text_color::red,
				std::monostate{});

	if(positive_is_green)
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::green : text::text_color::red);
	else
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::red : text::text_color::green);

	text::add_space_to_layout_box(ws, layout, box);
}
void display_value(text::fp_three_places value, bool positive_is_green, sys::state& ws, text::layout_base& layout,
		text::layout_box& box) {

	if(value.value >= 0)
		text::add_to_layout_box(ws, layout, box, "+", positive_is_green ? text::text_color::green : text::text_color::red,
				std::monostate{});

	if(positive_is_green)
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::green : text::text_color::red);
	else
		text::add_to_layout_box(ws, layout, box, value, value.value >= 0 ? text::text_color::red : text::text_color::green);

	text::add_space_to_layout_box(ws, layout, box);
}

uint32_t ef_none(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::add_to_layout_box(ws, layout, box, text::produce_simple_string(ws, "no_effect"));
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_capital(EFFECT_DISPLAY_PARAMS) {
	auto new_capital = trigger::payload(tval[1]).prov_id;
	auto box = text::open_layout_box(layout, indentation);
	text::add_to_layout_box(ws, layout, box, effect_words(ws, "move_capital_to"));
	text::add_space_to_layout_box(ws, layout, box);
	text::add_to_layout_box(ws, layout, box, new_capital);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_add_core_tag(EFFECT_DISPLAY_PARAMS) {
	auto tag = trigger::payload(tval[1]).tag_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::adj, ws.world.national_identity_get_adjective(tag));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_tag_state(EFFECT_DISPLAY_PARAMS) {
	auto tag = trigger::payload(tval[1]).tag_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::adj, ws.world.national_identity_get_adjective(tag));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_add_core_state_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_nation(this_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_state_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_prov(this_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_state_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_state(this_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_state_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_pop(this_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_state_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_prov(from_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_state_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_nation(from_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_state_reb(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_rebel(from_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_add_core_int(EFFECT_DISPLAY_PARAMS) {
	auto prov = trigger::payload(tval[1]).prov_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::add_to_layout_box(ws, layout, box, effect_words(ws, "add_core_to"));
		text::add_space_to_layout_box(ws, layout, box);
		text::add_to_layout_box(ws, layout, box, prov);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_add_core_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_nation(this_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_prov(this_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_state(this_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_pop(this_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_nation(from_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_prov(from_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_core_reb(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_rebel(from_slot));
		effect_text(ws, layout, box, "add_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_tag(EFFECT_DISPLAY_PARAMS) {
	auto tag = trigger::payload(tval[1]).tag_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::adj, ws.world.national_identity_get_adjective(tag));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_tag_state(EFFECT_DISPLAY_PARAMS) {
	auto tag = trigger::payload(tval[1]).tag_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::adj, ws.world.national_identity_get_adjective(tag));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_int(EFFECT_DISPLAY_PARAMS) {
	auto prov = trigger::payload(tval[1]).prov_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::add_to_layout_box(ws, layout, box, effect_words(ws, "remove_core_from"));
		text::add_space_to_layout_box(ws, layout, box);
		text::add_to_layout_box(ws, layout, box, prov);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_nation(this_slot));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_prov(this_slot));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_state(this_slot));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_this_to_map(ws, m, trigger::to_pop(this_slot));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_nation(from_slot));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_prov(from_slot));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_core_reb(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_adj_from_to_map(ws, m, trigger::to_rebel(from_slot));
		effect_text(ws, layout, box, "remove_x_core", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_region_name_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		dcon::text_key name{ dcon::text_key::value_base_t(trigger::read_int32_t_from_payload(tval + 1)) };
		text::add_to_substitution_map(m, text::variable_type::text, name);
		effect_text(ws, layout, box, "change_name_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_region_name_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		dcon::text_key name{ dcon::text_key::value_base_t(trigger::read_int32_t_from_payload(tval + 1)) };
		text::add_to_substitution_map(m, text::variable_type::text, name);
		effect_text(ws, layout, box, "change_state_name_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_trade_goods(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);

		auto cid = trigger::payload(tval[1]).com_id;
		std::string padding = cid.index() < 10 ? "0" : "";
		std::string description = "@$" + padding + std::to_string(cid.index());
		text::add_unparsed_text_to_layout_box(ws, layout, box, description);

		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.commodity_get_name(trigger::payload(tval[1]).com_id));
		effect_text(ws, layout, box, "change_rgo_production_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_accepted_culture(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.culture_get_name(trigger::payload(tval[1]).cul_id));
		effect_text(ws, layout, box, "make_accepted_culture", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_accepted_culture_union(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "union_culture_accepted", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_add_accepted_culture_this(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.nation_get_primary_culture(trigger::to_nation(this_slot)).get_name());
		effect_text(ws, layout, box, "make_accepted_culture", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_accepted_culture_from(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.nation_get_primary_culture(trigger::to_nation(from_slot)).get_name());
		effect_text(ws, layout, box, "make_accepted_culture", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_primary_culture(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.culture_get_name(trigger::payload(tval[1]).cul_id));
		effect_text(ws, layout, box, "primary_culture_changes_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
dcon::nation_id convert_this(sys::state& ws, dcon::nation_id n) {
	return n;
}
dcon::nation_id convert_this(sys::state& ws, dcon::state_instance_id p) {
	return ws.world.state_instance_get_nation_from_state_ownership(p);
}
dcon::nation_id convert_this(sys::state& ws, dcon::province_id p) {
	return ws.world.province_get_nation_from_province_ownership(p);
}
dcon::nation_id convert_this(sys::state& ws, dcon::pop_id p) {
	return nations::owner_of_pop(ws, p);
}
dcon::nation_id convert_this(sys::state& ws, dcon::rebel_faction_id p) {
	auto fp = fatten(ws.world, p);
	return fp.get_defection_target().get_nation_from_identity_holder();
}
template<typename T, typename F>
void add_to_map(sys::state& ws, text::substitution_map& map, T v, std::string_view alt, F const& f) {
	if(v) {
		text::add_to_substitution_map(map, text::variable_type::text, f(v));
	} else {
		if(auto const plain = find_plain_words(alt); !plain.empty()) {
			text::add_to_substitution_map(map, text::variable_type::text, plain);
		} else if(auto k = ws.lookup_key(alt); k) {
			text::add_to_substitution_map(map, text::variable_type::text, k);
		} else {
			text::add_to_substitution_map(map, text::variable_type::text, alt);
		}
	}
}
uint32_t ef_primary_culture_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, trigger::to_nation(this_slot), "this_nation_culture",
				[&](auto id) { return ws.world.culture_get_name(ws.world.nation_get_primary_culture(id)); });
		effect_text(ws, layout, box, "primary_culture_changes_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_primary_culture_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation_culture",
				[&](auto id) { return ws.world.culture_get_name(ws.world.nation_get_primary_culture(id)); });
		effect_text(ws, layout, box, "primary_culture_changes_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_primary_culture_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation_culture",
				[&](auto id) { return ws.world.culture_get_name(ws.world.nation_get_primary_culture(id)); });
		effect_text(ws, layout, box, "primary_culture_changes_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_primary_culture_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation_culture",
				[&](auto id) { return ws.world.culture_get_name(ws.world.nation_get_primary_culture(id)); });
		effect_text(ws, layout, box, "primary_culture_changes_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_primary_culture_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation_culture",
				[&](auto id) { return ws.world.culture_get_name(ws.world.nation_get_primary_culture(id)); });
		effect_text(ws, layout, box, "primary_culture_changes_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_accepted_culture(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.culture_get_name(trigger::payload(tval[1]).cul_id));
		effect_text(ws, layout, box, "alice_remove_accepted_culture", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_life_rating(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "life_rating", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_religion(EFFECT_DISPLAY_PARAMS) {
	{
		auto rel = trigger::payload(tval[1]).rel_id;
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.religion_get_name(rel));
		effect_text(ws, layout, box, "make_national_religion", m);
		text::close_layout_box(layout, box);
		auto mod_id = ws.world.religion_get_nation_modifier(rel);
		if(bool(mod_id) && ws.world.nation_get_dominant_religion(trigger::to_nation(primary_slot)) == rel) // it only counts then
			modifier_description(ws, layout, mod_id, indentation + indentation_amount);
	}
	return 0;
}
uint32_t ef_religion_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.religion_get_name(trigger::payload(tval[1]).rel_id));
		effect_text(ws, layout, box, "make_province_religion", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_religion_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.religion_get_name(trigger::payload(tval[1]).rel_id));
		effect_text(ws, layout, box, "make_pop_religion", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_set_culture_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.culture_get_name(trigger::payload(tval[1]).cul_id));
		effect_text(ws, layout, box, "make_pop_culture", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_is_slave_state_yes(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "make_slave_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_is_slave_pop_yes(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "make_slave_pop", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_research_points(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "research_points", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_tech_school(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "change_tech_school", m);
	text::close_layout_box(layout, box);
	if(ws.user_settings.spoilers) {
		modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + +indentation_amount, 1);
	}
	return 0;
}
uint32_t ef_government(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.government_type_get_name(trigger::payload(tval[1]).gov_id));
		effect_text(ws, layout, box, "change_government_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_government_reb(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		if(from_slot != -1) {
			auto new_gov = ws.world.rebel_faction_get_type(trigger::to_rebel(from_slot)).get_government_change(ws.world.nation_get_government_type(trigger::to_nation(primary_slot)));
			if(new_gov)
				text::add_to_substitution_map(m, text::variable_type::text, ws.world.government_type_get_name(new_gov));
		}
		effect_text(ws, layout, box, "change_government_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_treasury(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1);
	{
		auto box = text::open_layout_box(layout, indentation);
		display_value(text::fp_currency{ amount }, true, ws, layout, box);
		text::substitution_map m;
		effect_text(ws, layout, box, "add_to_treasury", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_war_exhaustion(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1) / 100.0f;

	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "military_war_exhaustion", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ amount }, false, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_diplo_points(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1);

	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "tb_diplomacy_diplopoints", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_one_place{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_suppression_points(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1);

	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "tb_suppression_points", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_one_place{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_prestige(EFFECT_DISPLAY_PARAMS) {
	auto delta = trigger::read_float_from_payload(tval + 1);
	float change = delta;
	if(primary_slot != -1) {
		auto prestige_multiplier =
			1.0f + ws.world.nation_get_modifier_values(trigger::to_nation(primary_slot), sys::national_mod_offsets::prestige);
		auto new_prestige = std::max(0.0f,
				ws.world.nation_get_prestige(trigger::to_nation(primary_slot)) + (delta > 0 ? (delta * prestige_multiplier) : delta));
		change = (new_prestige - ws.world.nation_get_prestige(trigger::to_nation(primary_slot)));
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "prestige", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(change), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_tag(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, trigger::payload(tval[1]).tag_id);
		effect_text(ws, layout, box, "become_blank", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_tag_culture(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		if(primary_slot != -1) {
			auto prim_culture = ws.world.nation_get_primary_culture(trigger::to_nation(primary_slot));
			auto cg = ws.world.culture_get_group_from_culture_group_membership(prim_culture);
			auto u = ws.world.culture_group_get_identity_from_cultural_union_of(cg);
			text::add_to_substitution_map(m, text::variable_type::text, u);
		} else {
			if(auto k = ws.lookup_key(std::string_view("cultural_union_nation")); k) {
				text::add_to_substitution_map(m, text::variable_type::text, k);
			}
		}
		effect_text(ws, layout, box, "become_blank", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_tag_no_core_switch(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, trigger::payload(tval[1]).tag_id);
		effect_text(ws, layout, box, "player_control_change", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_tag_no_core_switch_culture(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		if(primary_slot != -1) {
			auto prim_culture = ws.world.nation_get_primary_culture(trigger::to_nation(primary_slot));
			auto cg = ws.world.culture_get_group_from_culture_group_membership(prim_culture);
			auto u = ws.world.culture_group_get_identity_from_cultural_union_of(cg);
			text::add_to_substitution_map(m, text::variable_type::text, u);
		} else {
			if(auto k = ws.lookup_key(std::string_view("cultural_union_nation")); k) {
				text::add_to_substitution_map(m, text::variable_type::text, k);
			}
		}
		effect_text(ws, layout, box, "player_control_change", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_set_country_flag(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.national_definitions.flag_variable_names[trigger::payload(tval[1]).natf_id]);
		effect_text(ws, layout, box, "set_national_flag", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_clr_country_flag(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.national_definitions.flag_variable_names[trigger::payload(tval[1]).natf_id]);
		effect_text(ws, layout, box, "remove_national_flag", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_military_access(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "get_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_military_access_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "get_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_military_access_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "get_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_military_access_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "get_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_military_access_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "get_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_badboy(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1);
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "infamy", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_one_place{ amount }, false, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "change_province_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_state(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "change_state_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_state_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_state_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_state_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_state_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_state_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_state_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_state_reb(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_rebel(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_secede_province_reb(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_rebel(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_owner", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_inherit(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "annex_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_inherit_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annex_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_inherit_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annex_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_inherit_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annex_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_inherit_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annex_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_inherit_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annex_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_inherit_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annex_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_annex_to(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "annexed_by_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_annex_to_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annexed_by_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_annex_to_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annexed_by_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_annex_to_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annexed_by_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_annex_to_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annexed_by_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_annex_to_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annexed_by_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_annex_to_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "annexed_by_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, trigger::payload(tval[1]).tag_id);
		effect_text(ws, layout, box, "core_return", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "core_return", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "core_return", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "core_return", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "core_return", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "core_return", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "core_return", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "change_province_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_province_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_state(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "change_state_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_state_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_state_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_state_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_controller_state_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "change_state_controller", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_infrastructure(EFFECT_DISPLAY_PARAMS) {
	auto type = economy::province_building_type::railroad;
	auto amount = trigger::payload(tval[1]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, economy::province_building_type_get_level_text(type), m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(amount), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_money(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1);
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "pop_savings", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_currency{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_leadership(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::payload(tval[1]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "leadership_points", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(amount), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_vassal(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "become_vassal", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_vassal_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "become_vassal", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_vassal_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "become_vassal", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_vassal_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "become_vassal", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_vassal_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "become_vassal", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_military_access(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "lose_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_military_access_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "lose_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_military_access_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "lose_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_military_access_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "lose_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_military_access_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "lose_access_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_leave_alliance(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "end_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_leave_alliance_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "end_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_leave_alliance_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "end_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_leave_alliance_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "end_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_leave_alliance_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "end_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_war(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "end_war_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_war_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "end_war_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_war_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "end_war_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_war_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "end_war_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_end_war_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "end_war_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_enable_ideology(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
	effect_text(ws, layout, box, "enable_ideology", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_ruling_party_ideology(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
	effect_text(ws, layout, box, "change_ruling_party", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_plurality(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1) / 100.0f;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "plurality", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_province_modifier(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "remove_prov_mod", m);
	text::close_layout_box(layout, box);
	modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	return 0;
}
uint32_t ef_remove_country_modifier(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "remove_nat_mod", m);
	text::close_layout_box(layout, box);
	modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	return 0;
}
uint32_t ef_create_alliance(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "make_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_alliance_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "make_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_alliance_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "make_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_alliance_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "make_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_create_alliance_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "make_alliance", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_vassal(EFFECT_DISPLAY_PARAMS) {
	auto holder = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(!holder)
		return 0;
	auto hprovs = ws.world.nation_get_province_ownership(holder);
	if(hprovs.begin() == hprovs.end()) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		effect_text(ws, layout, box, "release_as_vassal", m);
		text::close_layout_box(layout, box);
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		effect_text(ws, layout, box, "becomes_independent", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_vassal_this_nation(EFFECT_DISPLAY_PARAMS) {
	auto holder = trigger::to_nation(this_slot);
	auto hprovs = ws.world.nation_get_province_ownership(holder);
	if(hprovs.begin() == hprovs.end()) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		effect_text(ws, layout, box, "release_as_vassal", m);
		text::close_layout_box(layout, box);
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "becomes_independent", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_vassal_this_province(EFFECT_DISPLAY_PARAMS) {
	auto holder = ws.world.province_get_nation_from_province_ownership(trigger::to_prov(this_slot));
	auto hprovs = ws.world.nation_get_province_ownership(holder);
	if(hprovs.begin() == hprovs.end()) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		effect_text(ws, layout, box, "release_as_vassal", m);
		text::close_layout_box(layout, box);
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "becomes_independent", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_vassal_from_nation(EFFECT_DISPLAY_PARAMS) {
	auto holder = trigger::to_nation(from_slot);
	auto hprovs = ws.world.nation_get_province_ownership(holder);
	if(hprovs.begin() == hprovs.end()) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		effect_text(ws, layout, box, "release_as_vassal", m);
		text::close_layout_box(layout, box);
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "becomes_independent", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_vassal_from_province(EFFECT_DISPLAY_PARAMS) {
	auto holder = ws.world.province_get_nation_from_province_ownership(trigger::to_prov(from_slot));
	auto hprovs = ws.world.nation_get_province_ownership(holder);
	if(hprovs.begin() == hprovs.end()) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		effect_text(ws, layout, box, "release_as_vassal", m);
		text::close_layout_box(layout, box);
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "becomes_independent", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_release_vassal_reb(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	add_to_map(ws, m, convert_this(ws, trigger::to_rebel(from_slot)), "from_nation", [](auto x) { return x; });
	effect_text(ws, layout, box, "release_as_independent", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_release_vassal_random(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	effect_text(ws, layout, box, "no_effect");
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_change_province_name(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	dcon::text_key name{ dcon::text_key::value_base_t(trigger::read_int32_t_from_payload(tval + 1)) };
	text::add_to_substitution_map(m, text::variable_type::text, name);
	effect_text(ws, layout, box, "change_name_to", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_enable_canal(EFFECT_DISPLAY_PARAMS) {
	static constexpr std::string_view canals[] = { "Kiel Canal", "Suez Canal", "Panama Canal" };
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::name, tval[1] >= 1 && tval[1] <= std::size(canals) ? canals[tval[1] - 1] : std::string_view("canal"));
	effect_text(ws, layout, box, "enable_canal", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_set_global_flag(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1]).glob_id]);
		effect_text(ws, layout, box, "set_global_flag", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_clr_global_flag(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1]).glob_id]);
		effect_text(ws, layout, box, "remove_global_flag", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_nationalvalue_province(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "change_national_value", m);
	text::close_layout_box(layout, box);
	if(ws.user_settings.spoilers) {
		modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	}
	return 0;
}
uint32_t ef_nationalvalue_nation(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "change_national_value", m);
	text::close_layout_box(layout, box);
	if(ws.user_settings.spoilers) {
		modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	}
	return 0;
}
uint32_t ef_civilized_yes(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		effect_text(ws, layout, box, "become_civ");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_civilized_no(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		effect_text(ws, layout, box, "become_unciv");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_is_slave_state_no(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		effect_text(ws, layout, box, "free_slave_state");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_is_slave_pop_no(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		effect_text(ws, layout, box, "free_slave_pop");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_election(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		effect_text(ws, layout, box, "hold_election");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_social_reform(EFFECT_DISPLAY_PARAMS) {
	{
		auto opt = fatten(ws.world, trigger::payload(tval[1]).opt_id);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::issue, opt.get_parent_issue().get_name());
		text::add_to_substitution_map(m, text::variable_type::text, opt.get_name());
		effect_text(ws, layout, box, "issue_change", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_political_reform(EFFECT_DISPLAY_PARAMS) {
	{
		auto opt = fatten(ws.world, trigger::payload(tval[1]).opt_id);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::issue, opt.get_parent_issue().get_name());
		text::add_to_substitution_map(m, text::variable_type::text, opt.get_name());
		effect_text(ws, layout, box, "issue_change", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_tax_relative_income(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1);
	if(primary_slot != -1) {
		auto income = ws.world.nation_get_total_poor_income(trigger::to_nation(primary_slot)) +
			ws.world.nation_get_total_middle_income(trigger::to_nation(primary_slot)) +
			ws.world.nation_get_total_rich_income(trigger::to_nation(primary_slot));
		auto combined_amount = income * amount;

		auto box = text::open_layout_box(layout, indentation);
		display_value(text::fp_currency{ combined_amount }, true, ws, layout, box);
		text::substitution_map m;
		effect_text(ws, layout, box, "add_to_treasury", m);
		text::close_layout_box(layout, box);
	} else {
		auto box = text::open_layout_box(layout, indentation);
		display_value(text::fp_percentage{ amount }, true, ws, layout, box);
		text::substitution_map m;
		effect_text(ws, layout, box, "add_relative_income", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_neutrality(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		effect_text(ws, layout, box, "make_neutral");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_reduce_pop(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "pop_size", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(text::fp_percentage{ trigger::read_float_from_payload(tval + 1) - 1.0f }, true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_reduce_pop_abs(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "pop_size", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(-1 * trigger::read_int32_t_from_payload(tval + 1), true, ws, layout, box);

	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_move_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, trigger::payload(tval[1]).prov_id);
		effect_text(ws, layout, box, "move_pop_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_pop_type(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.pop_type_get_name(trigger::payload(tval[1]).popt_id));
		effect_text(ws, layout, box, "change_pop_type", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_years_of_research(EFFECT_DISPLAY_PARAMS) {
	if(primary_slot != -1) {
		auto amount = trigger::read_float_from_payload(tval + 1);
		auto result = nations::daily_research_points(ws, trigger::to_nation(primary_slot)) * 365.0f * amount;

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "research_points", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(result), true, ws, layout, box);
		text::close_layout_box(layout, box);
		return 0;
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
		effect_text(ws, layout, box, "years_of_research", m);
		text::close_layout_box(layout, box);
		return 0;
	}
}
uint32_t ef_prestige_factor_positive(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "prestige", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(text::fp_percentage{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_prestige_factor_negative(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "prestige", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(text::fp_percentage{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_military_reform(EFFECT_DISPLAY_PARAMS) {
	{
		auto opt = fatten(ws.world, trigger::payload(tval[1]).ropt_id);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::issue, opt.get_parent_reform().get_name());
		text::add_to_substitution_map(m, text::variable_type::text, opt.get_name());
		effect_text(ws, layout, box, "issue_change", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_economic_reform(EFFECT_DISPLAY_PARAMS) {
	{
		auto opt = fatten(ws.world, trigger::payload(tval[1]).ropt_id);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::issue, opt.get_parent_reform().get_name());
		text::add_to_substitution_map(m, text::variable_type::text, opt.get_name());
		effect_text(ws, layout, box, "issue_change", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_random_military_reforms(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::value, int64_t(tval[1]));
		effect_text(ws, layout, box, "remove_mil_reforms", m);
		text::close_layout_box(layout, box);
	}
	return tval[1];
}
uint32_t ef_remove_random_economic_reforms(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::value, int64_t(tval[1]));
		effect_text(ws, layout, box, "remove_econ_reforms", m);
		text::close_layout_box(layout, box);
	}
	return tval[1];
}
uint32_t ef_add_crime(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.culture_definitions.crimes[trigger::payload(tval[1]).crm_id].name);
		effect_text(ws, layout, box, "add_crime", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_crime_none(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "remove_crime", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_nationalize(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "perform_nationalization", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_factory_in_capital_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.factory_type_get_name(trigger::payload(tval[1]).fac_id));
		effect_text(ws, layout, box, "build_factory_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_activate_technology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.technology_get_name(trigger::payload(tval[1]).tech_id));
		effect_text(ws, layout, box, "enable_technology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_activate_invention(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.invention_get_name(trigger::payload(tval[1]).invt_id));
		effect_text(ws, layout, box, "enable_invention", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_great_wars_enabled_yes(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "enable_great_wars", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_great_wars_enabled_no(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "disable_great_wars", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_world_wars_enabled_yes(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "enable_world_wars", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_world_wars_enabled_no(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "disable_world_wars", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_assimilate_province(EFFECT_DISPLAY_PARAMS) {
	if(auto owner = ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot)); owner) {
		auto owner_c = ws.world.nation_get_primary_culture(owner);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.culture_get_name(owner_c));
		effect_text(ws, layout, box, "assimilate_province", m);
		text::close_layout_box(layout, box);

		return 0;
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = effect_words(ws, "owner_primary_culture");
		text::add_to_substitution_map(m, text::variable_type::text, std::string_view{ t });
		effect_text(ws, layout, box, "assimilate_province", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_assimilate_state(EFFECT_DISPLAY_PARAMS) {
	if(auto owner = ws.world.state_instance_get_nation_from_state_ownership(trigger::to_state(primary_slot)); owner) {
		auto owner_c = ws.world.nation_get_primary_culture(owner);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.culture_get_name(owner_c));
		effect_text(ws, layout, box, "assimilate_province", m);
		text::close_layout_box(layout, box);

		return 0;
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = effect_words(ws, "owner_primary_culture");
		text::add_to_substitution_map(m, text::variable_type::text, std::string_view{ t });
		effect_text(ws, layout, box, "assimilate_province", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_assimilate_pop(EFFECT_DISPLAY_PARAMS) {
	if(auto owner = nations::owner_of_pop(ws, trigger::to_pop(primary_slot)); owner) {
		auto owner_c = ws.world.nation_get_primary_culture(owner);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.culture_get_name(owner_c));
		effect_text(ws, layout, box, "assimilate_pop", m);
		text::close_layout_box(layout, box);

		return 0;
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = effect_words(ws, "owner_primary_culture");
		text::add_to_substitution_map(m, text::variable_type::text, std::string_view{ t });
		effect_text(ws, layout, box, "assimilate_pop", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_literacy(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "literacy", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(text::fp_percentage{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_add_crisis_interest(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "add_crisis_interest", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_flashpoint_tension(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "flashpoint_tension_label", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(int64_t(trigger::read_float_from_payload(tval + 1)), true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_add_crisis_temperature(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "crisis_temperature_plain", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(int64_t(trigger::read_float_from_payload(tval + 1)), true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_consciousness(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "consciousness", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_militancy(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "militancy", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, false, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_rgo_size(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	effect_text(ws, layout, box, "rgo_size", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(int64_t(trigger::payload(tval[1]).signed_value), false, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_fort(EFFECT_DISPLAY_PARAMS) {
	auto type = economy::province_building_type::fort;
	auto amount = trigger::payload(tval[1]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, economy::province_building_type_get_level_text(type), m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(amount), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_naval_base(EFFECT_DISPLAY_PARAMS) {
	auto type = economy::province_building_type::naval_base;
	auto amount = trigger::payload(tval[1]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, economy::province_building_type_get_level_text(type), m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(amount), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_trigger_revolt_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "trigger_every_revolt", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).reb_id) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.rebel_type_get_name(trigger::payload(tval[1]).reb_id));
		effect_text(ws, layout, box, "of_type", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[2]).cul_id) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.culture_get_name(trigger::payload(tval[2]).cul_id));
		effect_text(ws, layout, box, "where_culture_is", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[3]).rel_id) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.religion_get_name(trigger::payload(tval[3]).rel_id));
		effect_text(ws, layout, box, "where_religion_is", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[4]).ideo_id) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[4]).ideo_id));
		effect_text(ws, layout, box, "where_ideology_is", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_trigger_revolt_state(EFFECT_DISPLAY_PARAMS) {
	return ef_trigger_revolt_nation(ws, tval, layout, 0, 0, 0, r_lo, r_hi, indentation);
}
uint32_t ef_trigger_revolt_province(EFFECT_DISPLAY_PARAMS) {
	return ef_trigger_revolt_nation(ws, tval, layout, 0, 0, 0, r_lo, r_hi, indentation);
}
uint32_t ef_diplomatic_influence(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "diplomatic_influence_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[2]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_diplomatic_influence_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "diplomatic_influence_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_diplomatic_influence_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "diplomatic_influence_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_diplomatic_influence_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "diplomatic_influence_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_diplomatic_influence_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "diplomatic_influence_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[2]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_province_modifier(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + trigger::payload(tval[2]).signed_value);
	effect_text(ws, layout, box, "add_modifier_until", m);
	text::close_layout_box(layout, box);
	modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	return 0;
}
uint32_t ef_add_province_modifier_no_duration(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "add_modifier", m);
	text::close_layout_box(layout, box);
	modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	return 0;
}
uint32_t ef_add_country_modifier(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + trigger::payload(tval[2]).signed_value);
	effect_text(ws, layout, box, "add_modifier_until", m);
	text::close_layout_box(layout, box);
	modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	return 0;
}
uint32_t ef_add_country_modifier_no_duration(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "add_modifier", m);
	text::close_layout_box(layout, box);
	modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	return 0;
}
uint32_t ef_casus_belli_tag(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	auto tag_target = trigger::payload(tval[3]).tag_id;

	auto target = ws.world.national_identity_get_nation_from_identity_holder(tag_target);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_months" : "add_cb_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_casus_belli_int(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	if(auto holder = ws.world.province_get_nation_from_province_ownership(trigger::payload(tval[3]).prov_id); holder) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_months" : "add_cb_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_casus_belli_this_nation(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_months" : "add_cb_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_casus_belli_this_state(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_months" : "add_cb_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_casus_belli_this_province(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_months" : "add_cb_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_casus_belli_this_pop(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_months" : "add_cb_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_casus_belli_from_nation(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_months" : "add_cb_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_casus_belli_from_province(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_months" : "add_cb_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_casus_belli_tag(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	auto tag_target = trigger::payload(tval[3]).tag_id;

	auto target = ws.world.national_identity_get_nation_from_identity_holder(tag_target);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_reversed_months" : "add_cb_reversed_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_casus_belli_int(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	if(auto holder = ws.world.province_get_nation_from_province_ownership(trigger::payload(tval[3]).prov_id); holder) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_reversed_months" : "add_cb_reversed_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_casus_belli_this_nation(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_reversed_months" : "add_cb_reversed_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_casus_belli_this_state(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_reversed_months" : "add_cb_reversed_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_casus_belli_this_province(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_reversed_months" : "add_cb_reversed_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_casus_belli_this_pop(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_reversed_months" : "add_cb_reversed_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_casus_belli_from_nation(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_reversed_months" : "add_cb_reversed_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_casus_belli_from_province(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto months = trigger::payload(tval[2]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + 31 * months);
		effect_text(ws, layout, box, months != 0 ? "add_cb_reversed_months" : "add_cb_reversed_no_months", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_casus_belli_tag(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto tag_target = trigger::payload(tval[2]).tag_id;

	auto target = ws.world.national_identity_get_nation_from_identity_holder(tag_target);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		effect_text(ws, layout, box, "remove_cb", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_casus_belli_int(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	if(auto holder = ws.world.province_get_nation_from_province_ownership(trigger::payload(tval[2]).prov_id); holder) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		effect_text(ws, layout, box, "remove_cb", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_casus_belli_this_nation(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		effect_text(ws, layout, box, "remove_cb", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_casus_belli_this_state(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		effect_text(ws, layout, box, "remove_cb", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_casus_belli_this_province(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		effect_text(ws, layout, box, "remove_cb", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_casus_belli_this_pop(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		effect_text(ws, layout, box, "remove_cb", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_casus_belli_from_nation(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		effect_text(ws, layout, box, "remove_cb", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_remove_casus_belli_from_province(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		add_target_nation_to_map(m, primary_slot);
		effect_text(ws, layout, box, "remove_cb", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_this_remove_casus_belli_tag(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	auto tag_target = trigger::payload(tval[2]).tag_id;

	auto target = ws.world.national_identity_get_nation_from_identity_holder(tag_target);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		effect_text(ws, layout, box, "remove_cb_reversed", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_this_remove_casus_belli_int(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	if(auto holder = ws.world.province_get_nation_from_province_ownership(trigger::payload(tval[2]).prov_id); holder) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, holder);
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		effect_text(ws, layout, box, "remove_cb_reversed", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_this_remove_casus_belli_this_nation(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		effect_text(ws, layout, box, "remove_cb_reversed", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_this_remove_casus_belli_this_state(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		effect_text(ws, layout, box, "remove_cb_reversed", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_this_remove_casus_belli_this_province(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		effect_text(ws, layout, box, "remove_cb_reversed", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_this_remove_casus_belli_this_pop(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		effect_text(ws, layout, box, "remove_cb_reversed", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_this_remove_casus_belli_from_nation(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		effect_text(ws, layout, box, "remove_cb_reversed", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_this_remove_casus_belli_from_province(EFFECT_DISPLAY_PARAMS) {
	auto type = trigger::payload(tval[1]).cb_id;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::name, ws.world.cb_type_get_name(type));
		effect_text(ws, layout, box, "remove_cb_reversed", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_add_truce_tag(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(!target)
		return 0;
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, target);
	text::add_to_substitution_map(m, text::variable_type::y, ws.current_date + int32_t(tval[2] * 30.5));
	effect_text(ws, layout, box, "att_truce_with", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_add_truce_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::y, ws.current_date + int32_t(tval[1] * 30.5));
		effect_text(ws, layout, box, "att_truce_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_truce_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::y, ws.current_date + int32_t(tval[1] * 30.5));
		effect_text(ws, layout, box, "att_truce_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_truce_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::y, ws.current_date + int32_t(tval[1] * 30.5));
		effect_text(ws, layout, box, "att_truce_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_truce_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::y, ws.current_date + int32_t(tval[1] * 30.5));
		effect_text(ws, layout, box, "att_truce_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_truce_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::y, ws.current_date + int32_t(tval[1] * 30.5));
		effect_text(ws, layout, box, "att_truce_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_truce_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		text::add_to_substitution_map(m, text::variable_type::y, ws.current_date + int32_t(tval[1] * 30.5));
		effect_text(ws, layout, box, "att_truce_with", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_call_allies(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	effect_text(ws, layout, box, "att_call_allies_effect");
	text::close_layout_box(layout, box);
	return 0;
}

uint32_t ef_ruling_party_this(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.nation_get_ruling_party(trigger::to_nation(this_slot)).get_ideology().get_name());
	effect_text(ws, layout, box, "change_ruling_party", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_ruling_party_from(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.nation_get_ruling_party(trigger::to_nation(from_slot)).get_ideology().get_name());
	effect_text(ws, layout, box, "change_ruling_party", m);
	text::close_layout_box(layout, box);
	return 0;
}

uint32_t ef_war_tag(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(!target)
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[5]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[6]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[7]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[2]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[2]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[3]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[4]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_no_ally_tag(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(!target)
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "attacker_no_allies", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[5]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[6]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[7]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[2]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[2]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[3]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[4]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_no_ally_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "attacker_no_allies", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "attacker_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_no_ally_this_state(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_state(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "attacker_no_allies", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_no_ally_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "attacker_no_allies", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_no_ally_this_pop(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_pop(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "attacker_no_allies", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_no_ally_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "attacker_no_allies", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_war_no_ally_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "declare_war_on", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "attacker_no_allies", m);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[4]).cb_id));
		effect_text(ws, layout, box, "attacker_wg_label", m);
		text::close_layout_box(layout, box);
	}
	if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[5]).prov_id); si) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, si);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(auto t = trigger::payload(tval[6]).tag_id; t) {
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, t);
		effect_text(ws, layout, box, "for_text", m);
		text::close_layout_box(layout, box);
	}
	if(trigger::payload(tval[1]).cb_id) {
		{
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
			effect_text(ws, layout, box, "defender_wg_label", m);
			text::close_layout_box(layout, box);
		}
		if(auto si = ws.world.province_get_state_membership(trigger::payload(tval[2]).prov_id); si) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, si);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
		if(auto t = trigger::payload(tval[3]).tag_id; t) {
			auto box = text::open_layout_box(layout, indentation + indentation_amount);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, t);
			effect_text(ws, layout, box, "for_text", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_country_event_this_nation(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1, primary_slot, this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::nation});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_immediate_this_nation(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1, primary_slot, this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::nation});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_province_event_this_nation(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));

		populate_event_submap(ws, m, event::pending_human_p_event {r_lo, r_hi + 1,
			this_slot, ws.current_date, trigger::payload(tval[1]).pev_id, trigger::to_prov(primary_slot), event::slot_type::nation});

		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_province_event_immediate_this_nation(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_p_event {r_lo, r_hi + 1,
			this_slot, ws.current_date, trigger::payload(tval[1]).pev_id, trigger::to_prov(primary_slot), event::slot_type::nation});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_this_state(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1, primary_slot, this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::state});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_immediate_this_state(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1, primary_slot, this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::state});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_province_event_this_state(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_p_event {r_lo, r_hi + 1,
			this_slot, ws.current_date, trigger::payload(tval[1]).pev_id, trigger::to_prov(primary_slot), event::slot_type::state});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_province_event_immediate_this_state(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_p_event {r_lo, r_hi + 1,
			this_slot, ws.current_date, trigger::payload(tval[1]).pev_id, trigger::to_prov(primary_slot), event::slot_type::state});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_this_province(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1, primary_slot, this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::province});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_immediate_this_province(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1, primary_slot, this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::province});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_province_event_this_province(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_p_event {r_lo, r_hi + 1,
			this_slot, ws.current_date, trigger::payload(tval[1]).pev_id, trigger::to_prov(primary_slot), event::slot_type::province});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_province_event_immediate_this_province(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_p_event {r_lo, r_hi + 1,
			this_slot, ws.current_date, trigger::payload(tval[1]).pev_id, trigger::to_prov(primary_slot), event::slot_type::province});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_this_pop(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1, primary_slot, this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::pop});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_immediate_this_pop(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1, primary_slot, this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::pop});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_province_event_this_pop(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_p_event {r_lo, r_hi + 1,
			this_slot, ws.current_date, trigger::payload(tval[1]).pev_id, trigger::to_prov(primary_slot), event::slot_type::pop});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_province_event_immediate_this_pop(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_p_event {r_lo, r_hi + 1,
			this_slot, ws.current_date, trigger::payload(tval[1]).pev_id, trigger::to_prov(primary_slot), event::slot_type::pop});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_province_this_nation(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1,
			trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot))),
			this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::nation});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_immediate_province_this_nation(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1,
			trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot))),
			this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::nation});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_province_this_state(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1,
			trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot))),
			this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::state});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_immediate_province_this_state(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1,
			trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot))),
			this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::state});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_province_this_province(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1,
			trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot))),
			this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::province});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_immediate_province_this_province(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.national_event_get_name(trigger::payload(tval[1]).nev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1,
			trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot))),
			this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::province});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_province_this_pop(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1,
			trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot))),
			this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::pop});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_country_event_immediate_province_this_pop(EFFECT_DISPLAY_PARAMS) {
	if(!ws.key_is_localized(ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id)))
		return 0;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.world.provincial_event_get_name(trigger::payload(tval[1]).pev_id));
		populate_event_submap(ws, m, event::pending_human_n_event {r_lo, r_hi + 1,
			trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(primary_slot))),
			this_slot, ws.current_date, trigger::payload(tval[1]).nev_id, trigger::to_nation(primary_slot), event::slot_type::nation, event::slot_type::pop});
		event_text(ws, layout, box, tval, m);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_sub_unit_int(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "no_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_sub_unit_this(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "no_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_sub_unit_from(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "no_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_sub_unit_current(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "no_effect", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_set_variable(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.national_definitions.variable_names[trigger::payload(tval[1]).natv_id]);
		text::add_to_substitution_map(m, text::variable_type::value, text::fp_one_place{ trigger::read_float_from_payload(tval + 2) });
		effect_text(ws, layout, box, "set_national_variable_to", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_change_variable(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 2);
	if(amount >= 0) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.national_definitions.variable_names[trigger::payload(tval[1]).natv_id]);
		text::add_to_substitution_map(m, text::variable_type::value, text::fp_one_place{ amount });
		effect_text(ws, layout, box, "increase_national_variable_by", m);
		text::close_layout_box(layout, box);
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.national_definitions.variable_names[trigger::payload(tval[1]).natv_id]);
		text::add_to_substitution_map(m, text::variable_type::value, text::fp_one_place{ -amount });
		effect_text(ws, layout, box, "decrease_national_variable_by", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_upper_house(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "uh_support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "scaled_support", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "scaled_ideology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_unemployment(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		effect_text(ws, layout, box, "scaled_unemployment");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "scaled_support", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "scaled_ideology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_unemployment(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		effect_text(ws, layout, box, "scaled_unemployment");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_nation_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "scaled_support", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_nation_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "scaled_ideology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_nation_unemployment(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		effect_text(ws, layout, box, "scaled_unemployment");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_nation_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "scaled_support", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_nation_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "scaled_ideology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_nation_unemployment(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		effect_text(ws, layout, box, "scaled_unemployment");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_state_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "scaled_support", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_state_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "scaled_ideology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_state_unemployment(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		effect_text(ws, layout, box, "scaled_unemployment");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_state_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "scaled_support", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_state_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "scaled_ideology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_state_unemployment(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		effect_text(ws, layout, box, "scaled_unemployment");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_province_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "scaled_support", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_province_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "scaled_ideology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_militancy_province_unemployment(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		std::string t = text::produce_simple_string(ws, "militancy");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, false, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		effect_text(ws, layout, box, "scaled_unemployment");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_province_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "scaled_support", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_province_ideology(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "scaled_ideology", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_scaled_consciousness_province_unemployment(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		std::string t = text::produce_simple_string(ws, "consciousness");
		display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 1) }, true, ws, layout, box);
		text::add_to_layout_box(ws, layout, box, t);
		effect_text(ws, layout, box, "scaled_unemployment");
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_variable_good_name(EFFECT_DISPLAY_PARAMS) {
	auto const good = trigger::payload(tval[1]).com_id;
	auto box = text::open_layout_box(layout, indentation);
	text::add_unparsed_text_to_layout_box(ws, layout, box, std::string("@$") + (good.index() < 10 ? "0" : "") + std::to_string(good.index()));
	text::add_space_to_layout_box(ws, layout, box);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.commodity_get_name(good));
	effect_text(ws, layout, box, "stockpile_of", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_variable_good_name_province(EFFECT_DISPLAY_PARAMS) {
	auto const good = trigger::payload(tval[1]).com_id;
	auto box = text::open_layout_box(layout, indentation);
	text::add_unparsed_text_to_layout_box(ws, layout, box, std::string("@$") + (good.index() < 10 ? "0" : "") + std::to_string(good.index()));
	text::add_space_to_layout_box(ws, layout, box);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.commodity_get_name(good));
	effect_text(ws, layout, box, "stockpile_of", m);
	text::add_space_to_layout_box(ws, layout, box);
	display_value(text::fp_one_place{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_define_general(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "create_general", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_define_admiral(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, "create_admiral", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_dominant_issue(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_dominant_issue_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ trigger::read_float_from_payload(tval + 2) }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_war_goal(EFFECT_DISPLAY_PARAMS) {
	{
		auto amount = trigger::read_float_from_payload(tval + 2);
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.cb_type_get_name(trigger::payload(tval[1]).cb_id));
		std::string t;
		if(primary_slot != -1)
			text::add_to_substitution_map(m, text::variable_type::nation, trigger::to_nation(primary_slot));
		else {
			t = effect_words(ws, "this_nation");
			text::add_to_substitution_map(m, text::variable_type::nation, std::string_view{ t });
		}
		effect_text(ws, layout, box, "add_war_goal", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_move_issue_percentage_nation(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 3);
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ -amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[2]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_move_issue_percentage_state(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 3);
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ -amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[2]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_move_issue_percentage_province(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 3);
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ -amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[2]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_move_issue_percentage_pop(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 3);
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[1]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ -amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.issue_option_get_name(trigger::payload(tval[2]).opt_id));
		effect_text(ws, layout, box, "support_for_blank", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_party_loyalty_province(EFFECT_DISPLAY_PARAMS) {
	float amount = float(trigger::payload(tval[2]).signed_value) / 100.0f;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[1]).ideo_id));
		effect_text(ws, layout, box, "blank_loyalty", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_party_loyalty(EFFECT_DISPLAY_PARAMS) {
	float amount = float(trigger::payload(tval[3]).signed_value) / 100.0f;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::add_to_layout_box(ws, layout, box, trigger::payload(tval[1]).prov_id);
		text::close_layout_box(layout, box);
	}
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.ideology_get_name(trigger::payload(tval[2]).ideo_id));
		effect_text(ws, layout, box, "blank_loyalty", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(text::fp_percentage{ amount }, true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_railway_in_capital_yes_whole_state_yes_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "railroad_in_capital_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_railway_in_capital_yes_whole_state_no_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "railroad_in_capital_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_railway_in_capital_no_whole_state_yes_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "railroad_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_railway_in_capital_no_whole_state_no_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "railroad_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_fort_in_capital_yes_whole_state_yes_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "fort_in_capital_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_fort_in_capital_yes_whole_state_no_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "fort_in_capital_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_fort_in_capital_no_whole_state_yes_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "fort_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_fort_in_capital_no_whole_state_no_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "fort_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_reb(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_rebel(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_variable_tech_name_yes(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.technology_get_name(trigger::payload(tval[1]).tech_id));
		effect_text(ws, layout, box, "enable_blank", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_variable_tech_name_no(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.technology_get_name(trigger::payload(tval[1]).tech_id));
		effect_text(ws, layout, box, "disable_blank", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_variable_invention_name_yes(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.invention_get_name(trigger::payload(tval[1]).invt_id));
		effect_text(ws, layout, box, "enable_blank", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_variable_invention_name_no(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, ws.world.invention_get_name(trigger::payload(tval[1]).invt_id));
		effect_text(ws, layout, box, "disable_blank", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_set_country_flag_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text,
				ws.national_definitions.flag_variable_names[trigger::payload(tval[1]).natf_id]);
		effect_text(ws, layout, box, "o_set_national_flag", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_add_country_modifier_province(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	text::add_to_substitution_map(m, text::variable_type::date, ws.current_date + trigger::payload(tval[2]).signed_value);
	effect_text(ws, layout, box, "o_add_modifier_until", m);
	text::close_layout_box(layout, box);
	if(ws.user_settings.spoilers) {
		modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	}
	return 0;
}
uint32_t ef_add_country_modifier_province_no_duration(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "o_add_modifier", m);
	text::close_layout_box(layout, box);
	if(ws.user_settings.spoilers) {
		modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	}
	return 0;
}
uint32_t ef_relation_province(EFFECT_DISPLAY_PARAMS) {
	auto target = ws.world.national_identity_get_nation_from_identity_holder(trigger::payload(tval[1]).tag_id);
	if(target) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, target);
		effect_text(ws, layout, box, "o_relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[2]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_province_this_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "o_relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_province_this_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(this_slot)), "this_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "o_relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_province_from_nation(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_nation(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "o_relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_province_from_province(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_prov(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "o_relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_relation_province_reb(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		add_to_map(ws, m, convert_this(ws, trigger::to_rebel(from_slot)), "from_nation", [](auto x) { return x; });
		effect_text(ws, layout, box, "o_relations_with", m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(trigger::payload(tval[1]).signed_value), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_treasury_province(EFFECT_DISPLAY_PARAMS) {
	auto amount = trigger::read_float_from_payload(tval + 1);
	{
		auto box = text::open_layout_box(layout, indentation);
		display_value(text::fp_currency{ amount }, true, ws, layout, box);
		text::substitution_map m;
		effect_text(ws, layout, box, "o_add_to_treasury", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_kill_leader(EFFECT_DISPLAY_PARAMS) {
	dcon::unit_name_id ename{ dcon::unit_name_id::value_base_t(trigger::read_int32_t_from_payload(tval + 1)) };
	auto esv = ws.to_string_view(ename);
	auto box = text::open_layout_box(layout, indentation);
	effect_text(ws, layout, box, "e_kill_leader");
	text::add_space_to_layout_box(ws, layout, box);
	text::add_to_layout_box(ws, layout, box, esv);
	text::close_layout_box(layout, box);
	return 0;
}

//
// Banks
//
uint32_t ef_build_bank_in_capital_yes_whole_state_yes_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "bank_in_capital_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_bank_in_capital_yes_whole_state_no_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "bank_in_capital_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_bank_in_capital_no_whole_state_yes_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "bank_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_bank_in_capital_no_whole_state_no_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "bank_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}

//
// Universities
//
uint32_t ef_build_university_in_capital_yes_whole_state_yes_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "university_in_capital_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_university_in_capital_yes_whole_state_no_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "university_in_capital_state", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_university_in_capital_no_whole_state_yes_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "university_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_build_university_in_capital_no_whole_state_no_limit(EFFECT_DISPLAY_PARAMS) {
	{
		auto box = text::open_layout_box(layout, indentation + indentation_amount);
		text::substitution_map m;
		effect_text(ws, layout, box, "university_in_capital", m);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_bank(EFFECT_DISPLAY_PARAMS) {
	auto type = economy::province_building_type::bank;
	auto amount = trigger::payload(tval[1]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, economy::province_building_type_get_level_text(type), m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(amount), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}
uint32_t ef_university(EFFECT_DISPLAY_PARAMS) {
	auto type = economy::province_building_type::university;
	auto amount = trigger::payload(tval[1]).signed_value;
	{
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		effect_text(ws, layout, box, economy::province_building_type_get_level_text(type), m);
		text::add_space_to_layout_box(ws, layout, box);
		display_value(int64_t(amount), true, ws, layout, box);
		text::close_layout_box(layout, box);
	}
	return 0;
}

uint32_t ef_annex_to_null(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	effect_text(ws, layout, box, "e_annex_null");
	text::close_layout_box(layout, box);
	return 0;
}

uint32_t ef_fop_clr_global_flag_2(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 2; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_3(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 3; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_4(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 4; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_5(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 5; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_6(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 6; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_7(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 7; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_8(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 8; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_9(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 9; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_10(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 10; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_11(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 11; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_clr_global_flag_12(EFFECT_DISPLAY_PARAMS) {
	if(ws.user_settings.spoilers) {
		for(uint32_t i = 0; i < 11; i++) {
			auto box = text::open_layout_box(layout, indentation);
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::text, ws.national_definitions.global_flag_variable_names[trigger::payload(tval[1 + i]).glob_id]);
			effect_text(ws, layout, box, "remove_global_flag", m);
			text::close_layout_box(layout, box);
		}
	}
	return 0;
}
uint32_t ef_fop_change_province_name(EFFECT_DISPLAY_PARAMS) {
	auto p = trigger::payload(tval[3]).prov_id;
	auto box = text::open_layout_box(layout, indentation);
	text::add_to_layout_box(ws, layout, box, text::produce_simple_string(ws, ws.world.province_get_name(p)));
	text::add_space_to_layout_box(ws, layout, box);
	text::substitution_map m;
	dcon::text_key name{ dcon::text_key::value_base_t(trigger::read_int32_t_from_payload(tval + 1)) };
	text::add_to_substitution_map(m, text::variable_type::text, name);
	effect_text(ws, layout, box, "province_is_renamed", m);
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_change_terrain_pop(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "ett_change_pop_terrain_to", m);
	text::close_layout_box(layout, box);
	if(ws.user_settings.spoilers) {
		modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	}
	return 0;
}
uint32_t ef_change_terrain_province(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::substitution_map m;
	text::add_to_substitution_map(m, text::variable_type::text, ws.world.modifier_get_name(trigger::payload(tval[1]).mod_id));
	effect_text(ws, layout, box, "ett_change_province_terrain_to", m);
	text::close_layout_box(layout, box);
	if(ws.user_settings.spoilers) {
		modifier_description(ws, layout, trigger::payload(tval[1]).mod_id, indentation + indentation_amount);
	}
	return 0;
}
uint32_t ef_masquerade_as_nation_this(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::add_to_layout_box(ws, layout, box, effect_words(ws, "masquerade_as_nation"));
	text::add_space_to_layout_box(ws, layout, box);
	text::add_to_layout_box(ws, layout, box, text::get_name(ws, trigger::to_nation(this_slot)));
	text::close_layout_box(layout, box);
	return 0;
}
uint32_t ef_masquerade_as_nation_from(EFFECT_DISPLAY_PARAMS) {
	auto box = text::open_layout_box(layout, indentation);
	text::add_to_layout_box(ws, layout, box, effect_words(ws, "masquerade_as_nation"));
	text::add_space_to_layout_box(ws, layout, box);
	text::add_to_layout_box(ws, layout, box, text::get_name(ws, trigger::to_nation(from_slot)));
	text::close_layout_box(layout, box);
	return 0;
}

uint32_t ef_change_party_name(EFFECT_DISPLAY_PARAMS) {
	auto ideology = trigger::payload(tval[1]).ideo_id;
	dcon::text_key new_name{ dcon::text_key::value_base_t(trigger::read_int32_t_from_payload(tval + 2)) };

	if(ideology) {
		auto id_name = ws.world.ideology_get_name(ideology);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, new_name);
		text::add_to_substitution_map(m, text::variable_type::x, id_name);
		effect_text(ws, layout, box, "change_pname_to", m);
		text::close_layout_box(layout, box);
		return 0;
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, new_name);
		effect_text(ws, layout, box, "change_rpname_to", m);
		text::close_layout_box(layout, box);
		return 0;
	}
}

uint32_t ef_change_party_position(EFFECT_DISPLAY_PARAMS) {
	auto ideology = trigger::payload(tval[1]).ideo_id;
	dcon::issue_option_id new_opt = trigger::payload(tval[2]).opt_id;
	auto opt_name = ws.world.issue_option_get_name(new_opt);

	if(ideology) {
		auto id_name = ws.world.ideology_get_name(ideology);

		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, opt_name);
		text::add_to_substitution_map(m, text::variable_type::x, id_name);
		effect_text(ws, layout, box, "change_pposition_to", m);
		text::close_layout_box(layout, box);
		return 0;
	} else {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::text, opt_name);
		effect_text(ws, layout, box, "change_rpposition_to", m);
		text::close_layout_box(layout, box);
		return 0;
	}
}


uint32_t ef_change_factory_limit(EFFECT_DISPLAY_PARAMS) {
	auto commodity = trigger::payload(tval[1]).com_id;
	auto value = trigger::payload(tval[2]).value;

	if(commodity) {
		auto box = text::open_layout_box(layout, indentation);
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::good, ws.world.commodity_get_name(commodity));
		text::add_to_substitution_map(m, text::variable_type::value, value);
		effect_text(ws, layout, box, "change_factory_limit_by", m);
		text::close_layout_box(layout, box);
		return 0;
	}

	return 0;
}

inline constexpr uint32_t(*effect_functions[])(EFFECT_DISPLAY_PARAMS) = {
		ef_none,
		ef_capital,																// constexpr inline uint16_t capital = 0x0001;
		ef_add_core_tag,													// constexpr inline uint16_t add_core_tag = 0x0002;
		ef_add_core_int,													// constexpr inline uint16_t add_core_int = 0x0003;
		ef_add_core_this_nation,									// constexpr inline uint16_t add_core_this_nation = 0x0004;
		ef_add_core_this_province,								// constexpr inline uint16_t add_core_this_province = 0x0005;
		ef_add_core_this_state,										// constexpr inline uint16_t add_core_this_state = 0x0006;
		ef_add_core_this_pop,											// constexpr inline uint16_t add_core_this_pop = 0x0007;
		ef_add_core_from_province,								// constexpr inline uint16_t add_core_from_province = 0x0008;
		ef_add_core_from_nation,									// constexpr inline uint16_t add_core_from_nation = 0x0009;
		ef_add_core_reb,													// constexpr inline uint16_t add_core_reb = 0x000A;
		ef_remove_core_tag,												// constexpr inline uint16_t remove_core_tag = 0x000B;
		ef_remove_core_int,												// constexpr inline uint16_t remove_core_int = 0x000C;
		ef_remove_core_this_nation,								// constexpr inline uint16_t remove_core_this_nation = 0x000D;
		ef_remove_core_this_province,							// constexpr inline uint16_t remove_core_this_province = 0x000E;
		ef_remove_core_this_state,								// constexpr inline uint16_t remove_core_this_state = 0x000F;
		ef_remove_core_this_pop,									// constexpr inline uint16_t remove_core_this_pop = 0x0010;
		ef_remove_core_from_province,							// constexpr inline uint16_t remove_core_from_province = 0x0011;
		ef_remove_core_from_nation,								// constexpr inline uint16_t remove_core_from_nation = 0x0012;
		ef_remove_core_reb,												// constexpr inline uint16_t remove_core_reb = 0x0013;
		ef_change_region_name_state,							// constexpr inline uint16_t change_region_name_state = 0x0014;
		ef_change_region_name_province,						// constexpr inline uint16_t change_region_name_province = 0x0015;
		ef_trade_goods,														// constexpr inline uint16_t trade_goods = 0x0016;
		ef_add_accepted_culture,									// constexpr inline uint16_t add_accepted_culture = 0x0017;
		ef_add_accepted_culture_union,						// constexpr inline uint16_t add_accepted_culture_union = 0x0018;
		ef_primary_culture,												// constexpr inline uint16_t primary_culture = 0x0019;
		ef_primary_culture_this_nation,						// constexpr inline uint16_t primary_culture_this_nation = 0x001A;
		ef_primary_culture_this_state,						// constexpr inline uint16_t primary_culture_this_state = 0x001B;
		ef_primary_culture_this_province,					// constexpr inline uint16_t primary_culture_this_province = 0x001C;
		ef_primary_culture_this_pop,							// constexpr inline uint16_t primary_culture_this_pop = 0x001D;
		ef_primary_culture_from_nation,						// constexpr inline uint16_t primary_culture_from_nation = 0x001E;
		ef_remove_accepted_culture,								// constexpr inline uint16_t remove_accepted_culture = 0x001F;
		ef_life_rating,														// constexpr inline uint16_t life_rating = 0x0020;
		ef_religion,															// constexpr inline uint16_t religion = 0x0021;
		ef_is_slave_state_yes,										// constexpr inline uint16_t is_slave_state_yes = 0x0022;
		ef_is_slave_pop_yes,											// constexpr inline uint16_t is_slave_pop_yes = 0x0023;
		ef_research_points,												// constexpr inline uint16_t research_points = 0x0024;
		ef_tech_school,														// constexpr inline uint16_t tech_school = 0x0025;
		ef_government,														// constexpr inline uint16_t government = 0x0026;
		ef_government_reb,												// constexpr inline uint16_t government_reb = 0x0027;
		ef_treasury,															// constexpr inline uint16_t treasury = 0x0028;
		ef_war_exhaustion,												// constexpr inline uint16_t war_exhaustion = 0x0029;
		ef_prestige,															// constexpr inline uint16_t prestige = 0x002A;
		ef_change_tag,														// constexpr inline uint16_t change_tag = 0x002B;
		ef_change_tag_culture,										// constexpr inline uint16_t change_tag_culture = 0x002C;
		ef_change_tag_no_core_switch,							// constexpr inline uint16_t change_tag_no_core_switch = 0x002D;
		ef_change_tag_no_core_switch_culture,			// constexpr inline uint16_t change_tag_no_core_switch_culture = 0x002E;
		ef_set_country_flag,											// constexpr inline uint16_t set_country_flag = 0x002F;
		ef_clr_country_flag,											// constexpr inline uint16_t clr_country_flag = 0x0030;
		ef_military_access,												// constexpr inline uint16_t military_access = 0x0031;
		ef_military_access_this_nation,						// constexpr inline uint16_t military_access_this_nation = 0x0032;
		ef_military_access_this_province,					// constexpr inline uint16_t military_access_this_province = 0x0033;
		ef_military_access_from_nation,						// constexpr inline uint16_t military_access_from_nation = 0x0034;
		ef_military_access_from_province,					// constexpr inline uint16_t military_access_from_province = 0x0035;
		ef_badboy,																// constexpr inline uint16_t badboy = 0x0036;
		ef_secede_province,												// constexpr inline uint16_t secede_province = 0x0037;
		ef_secede_province_this_nation,						// constexpr inline uint16_t secede_province_this_nation = 0x0038;
		ef_secede_province_this_state,						// constexpr inline uint16_t secede_province_this_state = 0x0039;
		ef_secede_province_this_province,					// constexpr inline uint16_t secede_province_this_province = 0x003A;
		ef_secede_province_this_pop,							// constexpr inline uint16_t secede_province_this_pop = 0x003B;
		ef_secede_province_from_nation,						// constexpr inline uint16_t secede_province_from_nation = 0x003C;
		ef_secede_province_from_province,					// constexpr inline uint16_t secede_province_from_province = 0x003D;
		ef_secede_province_reb,										// constexpr inline uint16_t secede_province_reb = 0x003E;
		ef_inherit,																// constexpr inline uint16_t inherit = 0x003F;
		ef_inherit_this_nation,										// constexpr inline uint16_t inherit_this_nation = 0x0040;
		ef_inherit_this_state,										// constexpr inline uint16_t inherit_this_state = 0x0041;
		ef_inherit_this_province,									// constexpr inline uint16_t inherit_this_province = 0x0042;
		ef_inherit_this_pop,											// constexpr inline uint16_t inherit_this_pop = 0x0043;
		ef_inherit_from_nation,										// constexpr inline uint16_t inherit_from_nation = 0x0044;
		ef_inherit_from_province,									// constexpr inline uint16_t inherit_from_province = 0x0045;
		ef_annex_to,															// constexpr inline uint16_t annex_to = 0x0046;
		ef_annex_to_this_nation,									// constexpr inline uint16_t annex_to_this_nation = 0x0047;
		ef_annex_to_this_state,										// constexpr inline uint16_t annex_to_this_state = 0x0048;
		ef_annex_to_this_province,								// constexpr inline uint16_t annex_to_this_province = 0x0049;
		ef_annex_to_this_pop,											// constexpr inline uint16_t annex_to_this_pop = 0x004A;
		ef_annex_to_from_nation,									// constexpr inline uint16_t annex_to_from_nation = 0x004B;
		ef_annex_to_from_province,								// constexpr inline uint16_t annex_to_from_province = 0x004C;
		ef_release,																// constexpr inline uint16_t release = 0x004D;
		ef_release_this_nation,										// constexpr inline uint16_t release_this_nation = 0x004E;
		ef_release_this_state,										// constexpr inline uint16_t release_this_state = 0x004F;
		ef_release_this_province,									// constexpr inline uint16_t release_this_province = 0x0050;
		ef_release_this_pop,											// constexpr inline uint16_t release_this_pop = 0x0051;
		ef_release_from_nation,										// constexpr inline uint16_t release_from_nation = 0x0052;
		ef_release_from_province,									// constexpr inline uint16_t release_from_province = 0x0053;
		ef_change_controller,											// constexpr inline uint16_t change_controller = 0x0054;
		ef_change_controller_this_nation,					// constexpr inline uint16_t change_controller_this_nation = 0x0055;
		ef_change_controller_this_province,				// constexpr inline uint16_t change_controller_this_province = 0x0056;
		ef_change_controller_from_nation,					// constexpr inline uint16_t change_controller_from_nation = 0x0057;
		ef_change_controller_from_province,				// constexpr inline uint16_t change_controller_from_province = 0x0058;
		ef_infrastructure,												// constexpr inline uint16_t infrastructure = 0x0059;
		ef_money,																	// constexpr inline uint16_t money = 0x005A;
		ef_leadership,														// constexpr inline uint16_t leadership = 0x005B;
		ef_create_vassal,													// constexpr inline uint16_t create_vassal = 0x005C;
		ef_create_vassal_this_nation,							// constexpr inline uint16_t create_vassal_this_nation = 0x005D;
		ef_create_vassal_this_province,						// constexpr inline uint16_t create_vassal_this_province = 0x005E;
		ef_create_vassal_from_nation,							// constexpr inline uint16_t create_vassal_from_nation = 0x005F;
		ef_create_vassal_from_province,						// constexpr inline uint16_t create_vassal_from_province = 0x0060;
		ef_end_military_access,										// constexpr inline uint16_t end_military_access = 0x0061;
		ef_end_military_access_this_nation,				// constexpr inline uint16_t end_military_access_this_nation = 0x0062;
		ef_end_military_access_this_province,			// constexpr inline uint16_t end_military_access_this_province = 0x0063;
		ef_end_military_access_from_nation,				// constexpr inline uint16_t end_military_access_from_nation = 0x0064;
		ef_end_military_access_from_province,			// constexpr inline uint16_t end_military_access_from_province = 0x0065;
		ef_leave_alliance,												// constexpr inline uint16_t leave_alliance = 0x0066;
		ef_leave_alliance_this_nation,						// constexpr inline uint16_t leave_alliance_this_nation = 0x0067;
		ef_leave_alliance_this_province,					// constexpr inline uint16_t leave_alliance_this_province = 0x0068;
		ef_leave_alliance_from_nation,						// constexpr inline uint16_t leave_alliance_from_nation = 0x0069;
		ef_leave_alliance_from_province,					// constexpr inline uint16_t leave_alliance_from_province = 0x006A;
		ef_end_war,																// constexpr inline uint16_t end_war = 0x006B;
		ef_end_war_this_nation,										// constexpr inline uint16_t end_war_this_nation = 0x006C;
		ef_end_war_this_province,									// constexpr inline uint16_t end_war_this_province = 0x006D;
		ef_end_war_from_nation,										// constexpr inline uint16_t end_war_from_nation = 0x006E;
		ef_end_war_from_province,									// constexpr inline uint16_t end_war_from_province = 0x006F;
		ef_enable_ideology,												// constexpr inline uint16_t enable_ideology = 0x0070;
		ef_ruling_party_ideology,									// constexpr inline uint16_t ruling_party_ideology = 0x0071;
		ef_plurality,															// constexpr inline uint16_t plurality = 0x0072;
		ef_remove_province_modifier,							// constexpr inline uint16_t remove_province_modifier = 0x0073;
		ef_remove_country_modifier,								// constexpr inline uint16_t remove_country_modifier = 0x0074;
		ef_create_alliance,												// constexpr inline uint16_t create_alliance = 0x0075;
		ef_create_alliance_this_nation,						// constexpr inline uint16_t create_alliance_this_nation = 0x0076;
		ef_create_alliance_this_province,					// constexpr inline uint16_t create_alliance_this_province = 0x0077;
		ef_create_alliance_from_nation,						// constexpr inline uint16_t create_alliance_from_nation = 0x0078;
		ef_create_alliance_from_province,					// constexpr inline uint16_t create_alliance_from_province = 0x0079;
		ef_release_vassal,												// constexpr inline uint16_t release_vassal = 0x007A;
		ef_release_vassal_this_nation,						// constexpr inline uint16_t release_vassal_this_nation = 0x007B;
		ef_release_vassal_this_province,					// constexpr inline uint16_t release_vassal_this_province = 0x007C;
		ef_release_vassal_from_nation,						// constexpr inline uint16_t release_vassal_from_nation = 0x007D;
		ef_release_vassal_from_province,					// constexpr inline uint16_t release_vassal_from_province = 0x007E;
		ef_release_vassal_reb,										// constexpr inline uint16_t release_vassal_reb = 0x007F;
		ef_release_vassal_random,									// constexpr inline uint16_t release_vassal_random = 0x0080;
		ef_change_province_name,									// constexpr inline uint16_t change_province_name = 0x0081;
		ef_enable_canal,													// constexpr inline uint16_t enable_canal = 0x0082;
		ef_set_global_flag,												// constexpr inline uint16_t set_global_flag = 0x0083;
		ef_clr_global_flag,												// constexpr inline uint16_t clr_global_flag = 0x0084;
		ef_nationalvalue_province,								// constexpr inline uint16_t nationalvalue_province = 0x0085;
		ef_nationalvalue_nation,									// constexpr inline uint16_t nationalvalue_nation = 0x0086;
		ef_civilized_yes,													// constexpr inline uint16_t civilized_yes = 0x0087;
		ef_civilized_no,													// constexpr inline uint16_t civilized_no = 0x0088;
		ef_is_slave_state_no,											// constexpr inline uint16_t is_slave_state_no = 0x0089;
		ef_is_slave_pop_no,												// constexpr inline uint16_t is_slave_pop_no = 0x008A;
		ef_election,															// constexpr inline uint16_t election = 0x008B;
		ef_social_reform,													// constexpr inline uint16_t social_reform = 0x008C;
		ef_political_reform,											// constexpr inline uint16_t political_reform = 0x008D;
		ef_add_tax_relative_income,								// constexpr inline uint16_t add_tax_relative_income = 0x008E;
		ef_neutrality,														// constexpr inline uint16_t neutrality = 0x008F;
		ef_reduce_pop,														// constexpr inline uint16_t reduce_pop = 0x0090;
		ef_move_pop,															// constexpr inline uint16_t move_pop = 0x0091;
		ef_pop_type,															// constexpr inline uint16_t pop_type = 0x0092;
		ef_years_of_research,											// constexpr inline uint16_t years_of_research = 0x0093;
		ef_prestige_factor_positive,							// constexpr inline uint16_t prestige_factor_positive = 0x0094;
		ef_prestige_factor_negative,							// constexpr inline uint16_t prestige_factor_negative = 0x0095;
		ef_military_reform,												// constexpr inline uint16_t military_reform = 0x0096;
		ef_economic_reform,												// constexpr inline uint16_t economic_reform = 0x0097;
		ef_remove_random_military_reforms,				// constexpr inline uint16_t remove_random_military_reforms = 0x0098;
		ef_remove_random_economic_reforms,				// constexpr inline uint16_t remove_random_economic_reforms = 0x0099;
		ef_add_crime,															// constexpr inline uint16_t add_crime = 0x009A;
		ef_add_crime_none,												// constexpr inline uint16_t add_crime_none = 0x009B;
		ef_nationalize,														// constexpr inline uint16_t nationalize = 0x009C;
		ef_build_factory_in_capital_state,				// constexpr inline uint16_t build_factory_in_capital_state = 0x009D;
		ef_activate_technology,										// constexpr inline uint16_t activate_technology = 0x009E;
		ef_great_wars_enabled_yes,								// constexpr inline uint16_t great_wars_enabled_yes = 0x009F;
		ef_great_wars_enabled_no,									// constexpr inline uint16_t great_wars_enabled_no = 0x00A0;
		ef_world_wars_enabled_yes,								// constexpr inline uint16_t world_wars_enabled_yes = 0x00A1;
		ef_world_wars_enabled_no,									// constexpr inline uint16_t world_wars_enabled_no = 0x00A2;
		ef_assimilate_province,										// constexpr inline uint16_t assimilate_province = 0x00A3;
		ef_assimilate_pop,												// constexpr inline uint16_t assimilate_pop = 0x00A4;
		ef_literacy,															// constexpr inline uint16_t literacy = 0x00A5;
		ef_add_crisis_interest,										// constexpr inline uint16_t add_crisis_interest = 0x00A6;
		ef_flashpoint_tension,										// constexpr inline uint16_t flashpoint_tension = 0x00A7;
		ef_add_crisis_temperature,								// constexpr inline uint16_t add_crisis_temperature = 0x00A8;
		ef_consciousness,													// constexpr inline uint16_t consciousness = 0x00A9;
		ef_militancy,															// constexpr inline uint16_t militancy = 0x00AA;
		ef_rgo_size,															// constexpr inline uint16_t rgo_size = 0x00AB;
		ef_fort,																	// constexpr inline uint16_t fort = 0x00AC;
		ef_naval_base,														// constexpr inline uint16_t naval_base = 0x00AD;
		ef_trigger_revolt_nation,									// constexpr inline uint16_t trigger_revolt_nation = 0x00AE;
		ef_trigger_revolt_state,									// constexpr inline uint16_t trigger_revolt_state = 0x00AF;
		ef_trigger_revolt_province,								// constexpr inline uint16_t trigger_revolt_province = 0x00B0;
		ef_diplomatic_influence,									// constexpr inline uint16_t diplomatic_influence = 0x00B1;
		ef_diplomatic_influence_this_nation,			// constexpr inline uint16_t diplomatic_influence_this_nation = 0x00B2;
		ef_diplomatic_influence_this_province,		// constexpr inline uint16_t diplomatic_influence_this_province = 0x00B3;
		ef_diplomatic_influence_from_nation,			// constexpr inline uint16_t diplomatic_influence_from_nation = 0x00B4;
		ef_diplomatic_influence_from_province,		// constexpr inline uint16_t diplomatic_influence_from_province = 0x00B5;
		ef_relation,															// constexpr inline uint16_t relation = 0x00B6;
		ef_relation_this_nation,									// constexpr inline uint16_t relation_this_nation = 0x00B7;
		ef_relation_this_province,								// constexpr inline uint16_t relation_this_province = 0x00B8;
		ef_relation_from_nation,									// constexpr inline uint16_t relation_from_nation = 0x00B9;
		ef_relation_from_province,								// constexpr inline uint16_t relation_from_province = 0x00BA;
		ef_add_province_modifier,									// constexpr inline uint16_t add_province_modifier = 0x00BB;
		ef_add_province_modifier_no_duration,			// constexpr inline uint16_t add_province_modifier_no_duration = 0x00BC;
		ef_add_country_modifier,									// constexpr inline uint16_t add_country_modifier = 0x00BD;
		ef_add_country_modifier_no_duration,			// constexpr inline uint16_t add_country_modifier_no_duration = 0x00BE;
		ef_casus_belli_tag,												// constexpr inline uint16_t casus_belli_tag = 0x00BF;
		ef_casus_belli_int,												// constexpr inline uint16_t casus_belli_int = 0x00C0;
		ef_casus_belli_this_nation,								// constexpr inline uint16_t casus_belli_this_nation = 0x00C1;
		ef_casus_belli_this_state,								// constexpr inline uint16_t casus_belli_this_state = 0x00C2;
		ef_casus_belli_this_province,							// constexpr inline uint16_t casus_belli_this_province = 0x00C3;
		ef_casus_belli_this_pop,									// constexpr inline uint16_t casus_belli_this_pop = 0x00C4;
		ef_casus_belli_from_nation,								// constexpr inline uint16_t casus_belli_from_nation = 0x00C5;
		ef_casus_belli_from_province,							// constexpr inline uint16_t casus_belli_from_province = 0x00C6;
		ef_add_casus_belli_tag,										// constexpr inline uint16_t add_casus_belli_tag = 0x00C7;
		ef_add_casus_belli_int,										// constexpr inline uint16_t add_casus_belli_int = 0x00C8;
		ef_add_casus_belli_this_nation,						// constexpr inline uint16_t add_casus_belli_this_nation = 0x00C9;
		ef_add_casus_belli_this_state,						// constexpr inline uint16_t add_casus_belli_this_state = 0x00CA;
		ef_add_casus_belli_this_province,					// constexpr inline uint16_t add_casus_belli_this_province = 0x00CB;
		ef_add_casus_belli_this_pop,							// constexpr inline uint16_t add_casus_belli_this_pop = 0x00CC;
		ef_add_casus_belli_from_nation,						// constexpr inline uint16_t add_casus_belli_from_nation = 0x00CD;
		ef_add_casus_belli_from_province,					// constexpr inline uint16_t add_casus_belli_from_province = 0x00CE;
		ef_remove_casus_belli_tag,								// constexpr inline uint16_t remove_casus_belli_tag = 0x00CF;
		ef_remove_casus_belli_int,								// constexpr inline uint16_t remove_casus_belli_int = 0x00D0;
		ef_remove_casus_belli_this_nation,				// constexpr inline uint16_t remove_casus_belli_this_nation = 0x00D1;
		ef_remove_casus_belli_this_state,					// constexpr inline uint16_t remove_casus_belli_this_state = 0x00D2;
		ef_remove_casus_belli_this_province,			// constexpr inline uint16_t remove_casus_belli_this_province = 0x00D3;
		ef_remove_casus_belli_this_pop,						// constexpr inline uint16_t remove_casus_belli_this_pop = 0x00D4;
		ef_remove_casus_belli_from_nation,				// constexpr inline uint16_t remove_casus_belli_from_nation = 0x00D5;
		ef_remove_casus_belli_from_province,			// constexpr inline uint16_t remove_casus_belli_from_province = 0x00D6;
		ef_this_remove_casus_belli_tag,						// constexpr inline uint16_t this_remove_casus_belli_tag = 0x00D7;
		ef_this_remove_casus_belli_int,						// constexpr inline uint16_t this_remove_casus_belli_int = 0x00D8;
		ef_this_remove_casus_belli_this_nation,		// constexpr inline uint16_t this_remove_casus_belli_this_nation = 0x00D9;
		ef_this_remove_casus_belli_this_state,		// constexpr inline uint16_t this_remove_casus_belli_this_state = 0x00DA;
		ef_this_remove_casus_belli_this_province, // constexpr inline uint16_t this_remove_casus_belli_this_province = 0x00DB;
		ef_this_remove_casus_belli_this_pop,			// constexpr inline uint16_t this_remove_casus_belli_this_pop = 0x00DC;
		ef_this_remove_casus_belli_from_nation,		// constexpr inline uint16_t this_remove_casus_belli_from_nation = 0x00DD;
		ef_this_remove_casus_belli_from_province, // constexpr inline uint16_t this_remove_casus_belli_from_province = 0x00DE;
		ef_war_tag,																// constexpr inline uint16_t war_tag = 0x00DF;
		ef_war_this_nation,												// constexpr inline uint16_t war_this_nation = 0x00E0;
		ef_war_this_state,												// constexpr inline uint16_t war_this_state = 0x00E1;
		ef_war_this_province,											// constexpr inline uint16_t war_this_province = 0x00E2;
		ef_war_this_pop,													// constexpr inline uint16_t war_this_pop = 0x00E3;
		ef_war_from_nation,												// constexpr inline uint16_t war_from_nation = 0x00E4;
		ef_war_from_province,											// constexpr inline uint16_t war_from_province = 0x00E5;
		ef_war_no_ally_tag,												// constexpr inline uint16_t war_no_ally_tag = 0x00E6;
		ef_war_no_ally_this_nation,								// constexpr inline uint16_t war_no_ally_this_nation = 0x00E7;
		ef_war_no_ally_this_state,								// constexpr inline uint16_t war_no_ally_this_state = 0x00E8;
		ef_war_no_ally_this_province,							// constexpr inline uint16_t war_no_ally_this_province = 0x00E9;
		ef_war_no_ally_this_pop,									// constexpr inline uint16_t war_no_ally_this_pop = 0x00EA;
		ef_war_no_ally_from_nation,								// constexpr inline uint16_t war_no_ally_from_nation = 0x00EB;
		ef_war_no_ally_from_province,							// constexpr inline uint16_t war_no_ally_from_province = 0x00EC;
		ef_country_event_this_nation,							// constexpr inline uint16_t country_event_this_nation = 0x00ED;
		ef_country_event_immediate_this_nation,		// constexpr inline uint16_t country_event_immediate_this_nation = 0x00EE;
		ef_province_event_this_nation,						// constexpr inline uint16_t province_event_this_nation = 0x00EF;
		ef_province_event_immediate_this_nation,	// constexpr inline uint16_t province_event_immediate_this_nation = 0x00F0;
		ef_sub_unit_int,													// constexpr inline uint16_t sub_unit_int = 0x00F1;
		ef_sub_unit_this,													// constexpr inline uint16_t sub_unit_this = 0x00F2;
		ef_sub_unit_from,													// constexpr inline uint16_t sub_unit_from = 0x00F3;
		ef_sub_unit_current,											// constexpr inline uint16_t sub_unit_current = 0x00F4;
		ef_set_variable,													// constexpr inline uint16_t set_variable = 0x00F5;
		ef_change_variable,												// constexpr inline uint16_t change_variable = 0x00F6;
		ef_ideology,															// constexpr inline uint16_t ideology = 0x00F7;
		ef_upper_house,														// constexpr inline uint16_t upper_house = 0x00F8;
		ef_scaled_militancy_issue,								// constexpr inline uint16_t scaled_militancy_issue = 0x00F9;
		ef_scaled_militancy_ideology,							// constexpr inline uint16_t scaled_militancy_ideology = 0x00FA;
		ef_scaled_militancy_unemployment,					// constexpr inline uint16_t scaled_militancy_unemployment = 0x00FB;
		ef_scaled_consciousness_issue,						// constexpr inline uint16_t scaled_consciousness_issue = 0x00FC;
		ef_scaled_consciousness_ideology,					// constexpr inline uint16_t scaled_consciousness_ideology = 0x00FD;
		ef_scaled_consciousness_unemployment,			// constexpr inline uint16_t scaled_consciousness_unemployment = 0x00FE;
		ef_define_general,												// constexpr inline uint16_t define_general = 0x00FF;
		ef_define_admiral,												// constexpr inline uint16_t define_admiral = 0x0100;
		ef_dominant_issue,												// constexpr inline uint16_t dominant_issue = 0x0101;
		ef_add_war_goal,													// constexpr inline uint16_t add_war_goal = 0x0102;
		ef_move_issue_percentage_nation,					// constexpr inline uint16_t move_issue_percentage_nation = 0x0103;
		ef_move_issue_percentage_state,						// constexpr inline uint16_t move_issue_percentage_state = 0x0104;
		ef_move_issue_percentage_province,				// constexpr inline uint16_t move_issue_percentage_province = 0x0105;
		ef_move_issue_percentage_pop,							// constexpr inline uint16_t move_issue_percentage_pop = 0x0106;
		ef_party_loyalty,													// constexpr inline uint16_t party_loyalty = 0x0107;
		ef_party_loyalty_province,								// constexpr inline uint16_t party_loyalty_province = 0x0108;
		ef_variable_tech_name_no,									// constexpr inline uint16_t variable_tech_name_no = 0x0109;
		ef_variable_invention_name_yes,						// constexpr inline uint16_t variable_invention_name_yes = 0x010A;
		ef_build_railway_in_capital_yes_whole_state_yes_limit, // constexpr inline uint16_t build_railway_in_capital_yes_whole_state_yes_limit = 0x010B;
ef_build_railway_in_capital_yes_whole_state_no_limit,	 // constexpr inline uint16_t build_railway_in_capital_yes_whole_state_no_limit = 0x010C;
ef_build_railway_in_capital_no_whole_state_yes_limit,	 // constexpr inline uint16_t build_railway_in_capital_no_whole_state_yes_limit = 0x010D;
ef_build_railway_in_capital_no_whole_state_no_limit,	 // constexpr inline uint16_t build_railway_in_capital_no_whole_state_no_limit = 0x010E;
ef_build_fort_in_capital_yes_whole_state_yes_limit,		 // constexpr inline uint16_t build_fort_in_capital_yes_whole_state_yes_limit = 0x010F;
ef_build_fort_in_capital_yes_whole_state_no_limit, // constexpr inline uint16_t build_fort_in_capital_yes_whole_state_no_limit = 0x0110;
ef_build_fort_in_capital_no_whole_state_yes_limit, // constexpr inline uint16_t build_fort_in_capital_no_whole_state_yes_limit = 0x0111;
ef_build_fort_in_capital_no_whole_state_no_limit, // constexpr inline uint16_t build_fort_in_capital_no_whole_state_no_limit = 0x0112;
ef_relation_reb,																	// constexpr inline uint16_t relation_reb = 0x0113;
ef_variable_tech_name_yes,												// constexpr inline uint16_t variable_tech_name_yes = 0x0114;
ef_variable_good_name,														// constexpr inline uint16_t variable_good_name = 0x0115;
ef_set_country_flag_province,											// constexpr inline uint16_t set_country_flag_province = 0x0116;
ef_add_country_modifier_province,									// constexpr inline uint16_t add_country_modifier_province = 0x0117;
ef_add_country_modifier_province_no_duration, // constexpr inline uint16_t add_country_modifier_province_no_duration = 0x0118;
ef_dominant_issue_nation,											// constexpr inline uint16_t dominant_issue_nation = 0x0119;
ef_relation_province,													// constexpr inline uint16_t relation_province = 0x011A;
ef_relation_province_this_nation,							// constexpr inline uint16_t relation_province_this_nation = 0x011B;
ef_relation_province_this_province,						// constexpr inline uint16_t relation_province_this_province = 0x011C;
ef_relation_province_from_nation,							// constexpr inline uint16_t relation_province_from_nation = 0x011D;
ef_relation_province_from_province,						// constexpr inline uint16_t relation_province_from_province = 0x011E;
ef_relation_province_reb,											// constexpr inline uint16_t relation_province_reb = 0x011F;
ef_scaled_militancy_nation_issue,							// constexpr inline uint16_t scaled_militancy_nation_issue = 0x0120;
ef_scaled_militancy_nation_ideology,					// constexpr inline uint16_t scaled_militancy_nation_ideology = 0x0121;
ef_scaled_militancy_nation_unemployment,			// constexpr inline uint16_t scaled_militancy_nation_unemployment = 0x0122;
ef_scaled_consciousness_nation_issue,					// constexpr inline uint16_t scaled_consciousness_nation_issue = 0x0123;
ef_scaled_consciousness_nation_ideology,			// constexpr inline uint16_t scaled_consciousness_nation_ideology = 0x0124;
ef_scaled_consciousness_nation_unemployment,	// constexpr inline uint16_t scaled_consciousness_nation_unemployment = 0x0125;
ef_scaled_militancy_state_issue,							// constexpr inline uint16_t scaled_militancy_state_issue = 0x0126;
ef_scaled_militancy_state_ideology,						// constexpr inline uint16_t scaled_militancy_state_ideology = 0x0127;
ef_scaled_militancy_state_unemployment,				// constexpr inline uint16_t scaled_militancy_state_unemployment = 0x0128;
ef_scaled_consciousness_state_issue,					// constexpr inline uint16_t scaled_consciousness_state_issue = 0x0129;
ef_scaled_consciousness_state_ideology,				// constexpr inline uint16_t scaled_consciousness_state_ideology = 0x012A;
ef_scaled_consciousness_state_unemployment,		// constexpr inline uint16_t scaled_consciousness_state_unemployment = 0x012B;
ef_scaled_militancy_province_issue,						// constexpr inline uint16_t scaled_militancy_province_issue = 0x012C;
ef_scaled_militancy_province_ideology,				// constexpr inline uint16_t scaled_militancy_province_ideology = 0x012D;
ef_scaled_militancy_province_unemployment,		// constexpr inline uint16_t scaled_militancy_province_unemployment = 0x012E;
ef_scaled_consciousness_province_issue,				// constexpr inline uint16_t scaled_consciousness_province_issue = 0x012F;
ef_scaled_consciousness_province_ideology,		// constexpr inline uint16_t scaled_consciousness_province_ideology = 0x0130;
ef_scaled_consciousness_province_unemployment,	 // constexpr inline uint16_t scaled_consciousness_province_unemployment =
// 0x0131;
ef_variable_good_name_province,									 // constexpr inline uint16_t variable_good_name_province = 0x0132;
ef_treasury_province,														 // constexpr inline uint16_t treasury_province = 0x0133;
ef_country_event_this_state,										 // constexpr inline uint16_t country_event_this_state = 0x0134;
ef_country_event_immediate_this_state,					 // constexpr inline uint16_t country_event_immediate_this_state = 0x0135;
ef_province_event_this_state,										 // constexpr inline uint16_t province_event_this_state = 0x0136;
ef_province_event_immediate_this_state,					 // constexpr inline uint16_t province_event_immediate_this_state = 0x0137;
ef_country_event_this_province,									 // constexpr inline uint16_t country_event_this_province = 0x0138;
ef_country_event_immediate_this_province,				 // constexpr inline uint16_t country_event_immediate_this_province = 0x0139;
ef_province_event_this_province,								 // constexpr inline uint16_t province_event_this_province = 0x013A;
ef_province_event_immediate_this_province,			 // constexpr inline uint16_t province_event_immediate_this_province = 0x013B;
ef_country_event_this_pop,											 // constexpr inline uint16_t country_event_this_pop = 0x013C;
ef_country_event_immediate_this_pop,						 // constexpr inline uint16_t country_event_immediate_this_pop = 0x013D;
ef_province_event_this_pop,											 // constexpr inline uint16_t province_event_this_pop = 0x013E;
ef_province_event_immediate_this_pop,						 // constexpr inline uint16_t province_event_immediate_this_pop = 0x013F;
ef_country_event_province_this_nation,					 // constexpr inline uint16_t country_event_province_this_nation = 0x0140;
ef_country_event_immediate_province_this_nation, // constexpr inline uint16_t country_event_immediate_province_this_nation =
// 0x0141;
ef_country_event_province_this_state,						 // constexpr inline uint16_t country_event_province_this_state = 0x0142;
ef_country_event_immediate_province_this_state,	 // constexpr inline uint16_t country_event_immediate_province_this_state =
// 0x0143;
ef_country_event_province_this_province,				 // constexpr inline uint16_t country_event_province_this_province = 0x0144;
ef_country_event_immediate_province_this_province, // constexpr inline uint16_t country_event_immediate_province_this_province
// = 0x0145;
ef_country_event_province_this_pop,								 // constexpr inline uint16_t country_event_province_this_pop = 0x0146;
ef_country_event_immediate_province_this_pop, // constexpr inline uint16_t country_event_immediate_province_this_pop = 0x0147;
ef_activate_invention,												// constexpr inline uint16_t activate_invention = 0x0148;
ef_variable_invention_name_no,								// constexpr inline uint16_t variable_invention_name_no = 0x0149;
ef_add_core_tag_state,												// constexpr inline uint16_t add_core_tag_state = 0x014A;
ef_remove_core_tag_state,											// constexpr inline uint16_t remove_core_tag_state = 0x014B;
ef_secede_province_state,											// constexpr inline uint16_t secede_province_state = 0x014C;
ef_assimilate_state,													// constexpr inline uint16_t assimilate_state = 0x014D;
ef_add_core_state_this_nation, //constexpr inline uint16_t add_core_state_this_nation = 0x014E;
ef_add_core_state_this_province, //constexpr inline uint16_t add_core_state_this_province = 0x014F;
ef_add_core_state_this_state, //constexpr inline uint16_t add_core_state_this_state = 0x0150;
ef_add_core_state_this_pop, //constexpr inline uint16_t add_core_state_this_pop = 0x0151;
ef_add_core_state_from_province, //constexpr inline uint16_t add_core_state_from_province = 0x0152;
ef_add_core_state_from_nation, //constexpr inline uint16_t add_core_state_from_nation = 0x0153;
ef_add_core_state_reb, //constexpr inline uint16_t add_core_state_reb = 0x0154;
ef_add_province_modifier, //constexpr inline uint16_t add_province_modifier_state = 0x0155;
ef_add_province_modifier_no_duration, //constexpr inline uint16_t add_province_modifier_state_no_duration = 0x0156;
ef_remove_core_this_nation, //constexpr inline uint16_t remove_core_state_this_nation = 0x0157;
ef_remove_core_this_province, //constexpr inline uint16_t remove_core_state_this_province = 0x0158;
ef_remove_core_this_state, //constexpr inline uint16_t remove_core_state_this_state = 0x0159;
ef_remove_core_this_pop, //constexpr inline uint16_t remove_core_state_this_pop = 0x015A;
ef_remove_core_from_province, //constexpr inline uint16_t remove_core_state_from_province = 0x015B;
ef_remove_core_from_nation, //constexpr inline uint16_t remove_core_state_from_nation = 0x015C;
ef_remove_core_reb, //constexpr inline uint16_t remove_core_state_reb = 0x015D;
ef_remove_province_modifier, //constexpr inline uint16_t remove_province_modifier_state = 0x015E;
ef_life_rating, //constexpr inline uint16_t life_rating_state = 0x015F;
ef_secede_province_state_this_nation, //constexpr inline uint16_t secede_province_state_this_nation = 0x0160;
ef_secede_province_state_this_state, //constexpr inline uint16_t secede_province_state_this_state = 0x0161;
ef_secede_province_state_this_province, //constexpr inline uint16_t secede_province_state_this_province = 0x0162;
ef_secede_province_state_this_pop, //constexpr inline uint16_t secede_province_state_this_pop = 0x0163;
ef_secede_province_state_from_nation, //constexpr inline uint16_t secede_province_state_from_nation = 0x0164;
ef_secede_province_state_from_province, //constexpr inline uint16_t secede_province_state_from_province = 0x0165;
ef_secede_province_state_reb, //constexpr inline uint16_t secede_province_state_reb = 0x0166;
ef_infrastructure, //constexpr inline uint16_t infrastructure_state = 0x0167;
ef_fort, //constexpr inline uint16_t fort_state = 0x0168;
ef_naval_base, //constexpr inline uint16_t naval_base_state = 0x0169;
ef_is_slave_state_yes, //constexpr inline uint16_t is_slave_province_yes = 0x016A;
ef_is_slave_state_no, //constexpr inline uint16_t is_slave_province_no = 0x016B;
ef_change_controller_state, //constexpr inline uint16_t change_controller_state = 0x016C;
ef_change_controller_state_this_nation, //constexpr inline uint16_t change_controller_state_this_nation = 0x016D;
ef_change_controller_state_this_province, //constexpr inline uint16_t change_controller_state_this_province = 0x016E;
ef_change_controller_state_from_nation, //constexpr inline uint16_t change_controller_state_from_nation = 0x016F;
ef_change_controller_state_from_province, //constexpr inline uint16_t change_controller_state_from_province = 0x0170;
ef_reduce_pop, //constexpr inline uint16_t reduce_pop_province = 0x0171;
ef_reduce_pop, //constexpr inline uint16_t reduce_pop_state = 0x0172;
ef_reduce_pop, //constexpr inline uint16_t reduce_pop_nation = 0x0173;
ef_consciousness, //constexpr inline uint16_t consciousness_province = 0x0174;
ef_consciousness, //constexpr inline uint16_t consciousness_state = 0x0175;
ef_consciousness, //constexpr inline uint16_t consciousness_nation = 0x0176;
ef_militancy, //constexpr inline uint16_t militancy_province = 0x0177;
ef_militancy, //constexpr inline uint16_t militancy_state = 0x0178;
ef_militancy, //constexpr inline uint16_t militancy_nation = 0x0179;
ef_remove_core_tag, //constexpr inline uint16_t remove_core_tag_nation = 0x017A;
ef_remove_core_this_nation, //constexpr inline uint16_t remove_core_nation_this_nation = 0x017B;
ef_remove_core_this_province, //constexpr inline uint16_t remove_core_nation_this_province = 0x017C;
ef_remove_core_this_state, //constexpr inline uint16_t remove_core_nation_this_state = 0x017D;
ef_remove_core_this_pop, //constexpr inline uint16_t remove_core_nation_this_pop = 0x017E;
ef_remove_core_from_province, //constexpr inline uint16_t remove_core_nation_from_province = 0x017F;
ef_remove_core_from_nation, //constexpr inline uint16_t remove_core_nation_from_nation = 0x0180;
ef_remove_core_reb, //constexpr inline uint16_t remove_core_nation_reb = 0x0181;
ef_set_country_flag, //constexpr inline uint16_t set_country_flag_pop = 0x0182;
ef_social_reform, //constexpr inline uint16_t social_reform_province = 0x0183;
ef_political_reform, //constexpr inline uint16_t political_reform_province = 0x0184;
ef_flashpoint_tension, //constexpr inline uint16_t flashpoint_tension_province = 0x0185;
ef_release_vassal, //constexpr inline uint16_t release_vassal_province = 0x0186;
ef_release_vassal_this_nation, //constexpr inline uint16_t release_vassal_province_this_nation = 0x0187;
ef_release_vassal_this_province, //constexpr inline uint16_t release_vassal_province_this_province = 0x0188;
ef_release_vassal_from_nation, //constexpr inline uint16_t release_vassal_province_from_nation = 0x0189;
ef_release_vassal_from_province, //constexpr inline uint16_t release_vassal_province_from_province = 0x018A;
ef_release_vassal_reb, //constexpr inline uint16_t release_vassal_province_reb = 0x018B;
ef_release_vassal_random, //constexpr inline uint16_t release_vassal_province_random = 0x018C;
ef_build_bank_in_capital_yes_whole_state_yes_limit, // constexpr inline uint16_t build_bank_in_capital_yes_whole_state_yes_limit = 0x018D;
ef_build_bank_in_capital_yes_whole_state_no_limit,	// constexpr inline uint16_t build_bank_in_capital_yes_whole_state_no_limit = 0x018E;
ef_build_bank_in_capital_no_whole_state_yes_limit,	// constexpr inline uint16_t build_bank_in_capital_no_whole_state_yes_limit = 0x018F;
ef_build_bank_in_capital_no_whole_state_no_limit,	// constexpr inline uint16_t build_bank_in_capital_no_whole_state_no_limit = 0x0190;
ef_build_university_in_capital_yes_whole_state_yes_limit, // constexpr inline uint16_t build_university_in_capital_yes_whole_state_yes_limit = 0x0191;
ef_build_university_in_capital_yes_whole_state_no_limit,	// constexpr inline uint16_t build_university_in_capital_yes_whole_state_no_limit = 0x0192;
ef_build_university_in_capital_no_whole_state_yes_limit,	// constexpr inline uint16_t build_university_in_capital_no_whole_state_yes_limit = 0x0193;
ef_build_university_in_capital_no_whole_state_no_limit,	// constexpr inline uint16_t build_university_in_capital_no_whole_state_no_limit = 0x0194;
ef_bank, //constexpr inline uint16_t bank = 0x0195;
ef_bank, //constexpr inline uint16_t bank_state = 0x0196;
ef_university, //constexpr inline uint16_t university = 0x0197;
ef_university, // constexpr inline uint16_t university_state = 0x0198;
ef_kill_leader, //constexpr inline uint16_t kill_leader = 0x0199;
ef_annex_to_null, //constexpr inline uint16_t annex_to_null_nation = 0x019A;
ef_annex_to_null, //constexpr inline uint16_t annex_to_null_province = 0x019B;
ef_add_truce_tag, //constexpr inline uint16_t add_truce_tag = 0x019C
ef_add_truce_this_nation, //constexpr inline uint16_t add_truce_this_nation = 0x019D;
ef_add_truce_this_state, //constexpr inline uint16_t add_truce_this_state = 0x019E;
ef_add_truce_this_province, //constexpr inline uint16_t add_truce_this_province = 0x019F;
ef_add_truce_this_pop, //constexpr inline uint16_t add_truce_this_pop = 0x01A0;
ef_add_truce_from_nation, //constexpr inline uint16_t add_truce_from_nation = 0x01A1;
ef_add_truce_from_province, //constexpr inline uint16_t add_truce_from_province = 0x01A2;
ef_call_allies, //constexpr inline uint16_t call_allies = 0x01A3;
ef_ruling_party_this, //constexpr inline uint16_t ruling_party_this = 0x01A4;
ef_ruling_party_from, //constexpr inline uint16_t ruling_party_from = 0x01A5;
ef_add_accepted_culture_this, //constexpr inline uint16_t add_accepted_culture_this = 0x01A6;
ef_add_accepted_culture_union, //constexpr inline uint16_t add_accepted_culture_union_this = 0x01A7;
ef_add_accepted_culture_from, //constexpr inline uint16_t add_accepted_culture_from = 0x01A8;
ef_add_accepted_culture_union, //constexpr inline uint16_t add_accepted_culture_union_from = 0x01A9;
ef_fop_clr_global_flag_2, //constexpr inline uint16_t fop_clr_global_flag_2 = 0x01AA;
ef_fop_clr_global_flag_3, //constexpr inline uint16_t fop_clr_global_flag_3 = 0x01AB;
ef_fop_clr_global_flag_4, //constexpr inline uint16_t fop_clr_global_flag_4 = 0x01AC;
ef_fop_clr_global_flag_5, //constexpr inline uint16_t fop_clr_global_flag_5 = 0x01AD;
ef_fop_clr_global_flag_6, //constexpr inline uint16_t fop_clr_global_flag_6 = 0x01AE;
ef_fop_clr_global_flag_7, //constexpr inline uint16_t fop_clr_global_flag_7 = 0x01AF;
ef_fop_clr_global_flag_8, //constexpr inline uint16_t fop_clr_global_flag_8 = 0x01B0;
ef_fop_clr_global_flag_9, //constexpr inline uint16_t fop_clr_global_flag_9 = 0x01B1;
ef_fop_clr_global_flag_10, //constexpr inline uint16_t fop_clr_global_flag_10 = 0x01B2;
ef_fop_clr_global_flag_11, //constexpr inline uint16_t fop_clr_global_flag_11 = 0x01B3;
ef_fop_clr_global_flag_12, //constexpr inline uint16_t fop_clr_global_flag_12 = 0x01B4;
ef_fop_change_province_name, //constexpr inline uint16_t fop_change_province_name = 0x01B5;
ef_change_terrain_province, //constexpr inline uint16_t change_terrain_province = 0x01B6;
ef_change_terrain_pop, //constexpr inline uint16_t change_terrain_pop = 0x01B7;
ef_masquerade_as_nation_this, //constexpr inline uint16_t ef_masquerade_as_nation_this = 0x01B8;
ef_masquerade_as_nation_from, //constexpr inline uint16_t ef_masquerade_as_nation_from = 0x01B9;
ef_religion_province, // 0x01BA
ef_religion_pop, //0x01BB
ef_reduce_pop_abs, //0x01BC
ef_set_culture_pop, // 0x01BD
ef_change_party_name, //EFFECT_BYTECODE_ELEMENT(0x01BE, change_party_name, 3)
ef_change_party_position, //EFFECT_BYTECODE_ELEMENT(0x01BF, change_party_position, 2)
ef_diplo_points, //EFFECT_BYTECODE_ELEMENT(0x01C0, diplo_points, 2)
ef_suppression_points, // EFFECT_BYTECODE_ELEMENT(0x01C1, suppression_points, 2)
ef_change_factory_limit, // EFFECT_BYTECODE_ELEMENT(0x01C2, change_factory_limit, 2)
};

static_assert(std::size(effect_functions) == effect::first_scope_code);

//
// Who the effects are applied to
//
// The game draws its lots with numbers that the tooltip gets as well, so going through a script in the same way as effects.cpp
// tells who is really going to be affected. The tooltip shows their names, and none of the conditions with which the script
// looks for them.
//

enum class target_kind : uint8_t {
	none, // the same ones as outside of the scope
	nation,
	province,
	state,
	pop
};

enum class effect_moment : uint8_t {
	next, // is about to happen, with the numbers that the tooltip got
	possible, // could happen one day: the lots are not drawn yet
	past // has happened already: its conditions and its lots can not be looked at again
};

// One of those that an effect is applied to, with the numbers for the lots that are drawn there
struct effect_target {
	int32_t slot = -1;
	int32_t this_slot = -1;
	int32_t from_slot = -1;
	uint32_t r_hi = 0;
	uint32_t r_lo = 0;
	bool condition_met = false; // what an else_if looks at
};

// A line of the tooltip: an effect, or a heading and the lines below it
struct effect_line {
	uint16_t const* tval = nullptr;
	effect_target on;
	std::string heading;
	bool by_name = false; // the heading tells who is affected
	bool one_name = false; // the heading is a single name, which can be understood wherever it stands
	bool one_of = false; // only one of the lines below is going to happen
	std::vector<effect_line> inside;
};

struct effect_reader {
	sys::state& ws;
	effect_moment moment = effect_moment::next;

	effect_reader(sys::state& ws, effect_moment moment) : ws(ws), moment(moment) { }

	static uint16_t code_of(uint16_t const* tval) {
		return uint16_t(tval[0] & effect::code_mask);
	}
	static bool has_limit(uint16_t const* tval) {
		return (tval[0] & effect::scope_has_limit) != 0;
	}
	static bool picks_one(uint16_t const* tval) {
		return (tval[0] & effect::is_random_scope) != 0;
	}
	// The tag, the province, the region or the type of POP that is written in the name of a scope
	static trigger::payload named_in(uint16_t const* tval) {
		return trigger::payload(has_limit(tval) ? tval[3] : tval[2]);
	}

	template<typename F>
	static void for_each_inside(uint16_t const* tval, F&& f) {
		uint16_t const* const end = tval + 1 + effect::get_effect_scope_payload_size(tval);
		uint16_t const* inner = tval + 2 + effect::effect_scope_data_payload(tval[0]);
		while(inner < end) {
			f(inner);
			inner += 1 + effect::get_generic_effect_payload_size(inner);
		}
	}
	template<typename F>
	static void for_each_outcome(uint16_t const* tval, F&& f) { // of a random_list: its weight, its effect
		uint16_t const* const end = tval + 1 + effect::get_effect_scope_payload_size(tval);
		uint16_t const* outcome = tval + 3;
		while(outcome < end) {
			f(int32_t(outcome[0]), outcome + 1);
			outcome += 2 + effect::get_generic_effect_payload_size(outcome + 1);
		}
	}

	// What only matters to the scripts
	static bool is_script_note(uint16_t code) {
		switch(code) {
		case 0: // ef_none
		case effect::set_country_flag:
		case effect::clr_country_flag:
		case effect::set_country_flag_province:
		case effect::set_country_flag_pop:
		case effect::set_global_flag:
		case effect::clr_global_flag:
		case effect::fop_clr_global_flag_2:
		case effect::fop_clr_global_flag_3:
		case effect::fop_clr_global_flag_4:
		case effect::fop_clr_global_flag_5:
		case effect::fop_clr_global_flag_6:
		case effect::fop_clr_global_flag_7:
		case effect::fop_clr_global_flag_8:
		case effect::fop_clr_global_flag_9:
		case effect::fop_clr_global_flag_10:
		case effect::fop_clr_global_flag_11:
		case effect::fop_clr_global_flag_12:
		case effect::set_variable:
		case effect::change_variable:
		case effect::sub_unit_int:
		case effect::sub_unit_this:
		case effect::sub_unit_from:
		case effect::sub_unit_current:
		case effect::release_vassal_random:
		case effect::release_vassal_province_random:
			return true;
		default:
			return false;
		}
	}

	// What a script does to a province, but falls on the country that owns it
	static bool falls_on_the_owner(uint16_t code) {
		switch(code) {
		case effect::add_country_modifier_province:
		case effect::add_country_modifier_province_no_duration:
		case effect::relation_province:
		case effect::relation_province_this_nation:
		case effect::relation_province_this_province:
		case effect::relation_province_from_nation:
		case effect::relation_province_from_province:
		case effect::relation_province_reb:
		case effect::treasury_province:
		case effect::variable_good_name_province:
		case effect::nationalvalue_province:
		case effect::social_reform_province:
		case effect::political_reform_province:
		case effect::release_vassal_province:
		case effect::release_vassal_province_this_nation:
		case effect::release_vassal_province_this_province:
		case effect::release_vassal_province_from_nation:
		case effect::release_vassal_province_from_province:
		case effect::release_vassal_province_reb:
		case effect::country_event_province_this_nation:
		case effect::country_event_immediate_province_this_nation:
		case effect::country_event_province_this_state:
		case effect::country_event_immediate_province_this_state:
		case effect::country_event_province_this_province:
		case effect::country_event_immediate_province_this_province:
		case effect::country_event_province_this_pop:
		case effect::country_event_immediate_province_this_pop:
			return true;
		default:
			return false;
		}
	}

	static target_kind kind_of(uint16_t code) {
		switch(code) {
		case effect::generic_scope:
		case effect::if_scope:
		case effect::else_if_scope:
		case effect::random_list_scope:
		case effect::random_scope:
		case effect::random_by_modifier_scope:
		case effect::from_bounce_scope:
		case effect::this_bounce_scope:
			return target_kind::none;
		case effect::x_neighbor_province_scope:
		case effect::x_neighbor_province_scope_nation:
		case effect::x_empty_neighbor_province_scope:
		case effect::x_empty_neighbor_province_scope_nation:
		case effect::x_owned_scope_nation:
		case effect::x_owned_scope_state:
		case effect::x_core_scope:
		case effect::location_scope:
		case effect::capital_scope:
		case effect::capital_scope_province:
		case effect::this_scope_province:
		case effect::from_scope_province:
		case effect::sea_zone_scope:
		case effect::integer_scope:
		case effect::region_scope:
		case effect::region_proper_scope:
			return target_kind::province;
		case effect::x_state_scope:
		case effect::this_scope_state:
		case effect::from_scope_state:
		case effect::crisis_state_scope:
		case effect::state_scope_pop:
		case effect::state_scope_province:
			return target_kind::state;
		case effect::poor_strata_scope_nation:
		case effect::poor_strata_scope_state:
		case effect::poor_strata_scope_province:
		case effect::middle_strata_scope_nation:
		case effect::middle_strata_scope_state:
		case effect::middle_strata_scope_province:
		case effect::rich_strata_scope_nation:
		case effect::rich_strata_scope_state:
		case effect::rich_strata_scope_province:
		case effect::x_pop_scope_nation:
		case effect::x_pop_scope_state:
		case effect::x_pop_scope_province:
		case effect::pop_type_scope_nation:
		case effect::pop_type_scope_state:
		case effect::pop_type_scope_province:
		case effect::this_scope_pop:
		case effect::from_scope_pop:
			return target_kind::pop;
		default:
			return target_kind::nation;
		}
	}

	// Where a scope looks for its POPs
	static target_kind home_of_pops(uint16_t code) {
		switch(code) {
		case effect::poor_strata_scope_nation:
		case effect::middle_strata_scope_nation:
		case effect::rich_strata_scope_nation:
		case effect::x_pop_scope_nation:
		case effect::pop_type_scope_nation:
			return target_kind::nation;
		case effect::poor_strata_scope_state:
		case effect::middle_strata_scope_state:
		case effect::rich_strata_scope_state:
		case effect::x_pop_scope_state:
		case effect::pop_type_scope_state:
			return target_kind::state;
		case effect::poor_strata_scope_province:
		case effect::middle_strata_scope_province:
		case effect::rich_strata_scope_province:
		case effect::x_pop_scope_province:
		case effect::pop_type_scope_province:
			return target_kind::province;
		default:
			return target_kind::none;
		}
	}

	// The only social class that a scope looks at: -1 for all of them
	static int32_t strata_in(uint16_t code) {
		switch(code) {
		case effect::poor_strata_scope_nation:
		case effect::poor_strata_scope_state:
		case effect::poor_strata_scope_province:
			return int32_t(culture::pop_strata::poor);
		case effect::middle_strata_scope_nation:
		case effect::middle_strata_scope_state:
		case effect::middle_strata_scope_province:
			return int32_t(culture::pop_strata::middle);
		case effect::rich_strata_scope_nation:
		case effect::rich_strata_scope_state:
		case effect::rich_strata_scope_province:
			return int32_t(culture::pop_strata::rich);
		default:
			return -1;
		}
	}

	static bool names_a_pop_type(uint16_t code) {
		return code == effect::pop_type_scope_nation || code == effect::pop_type_scope_state || code == effect::pop_type_scope_province;
	}

	// Whether the members of a scope depend on the one that it is used on
	static bool looks_around(uint16_t code) {
		switch(code) {
		case effect::x_country_scope:
		case effect::x_country_scope_nation:
		case effect::x_event_country_scope:
		case effect::x_event_country_scope_nation:
		case effect::x_decision_country_scope:
		case effect::x_decision_country_scope_nation:
		case effect::x_greater_power_scope:
		case effect::crisis_state_scope:
		case effect::tag_scope:
		case effect::integer_scope:
		case effect::region_scope:
		case effect::region_proper_scope:
			return false;
		default:
			return true;
		}
	}

	static bool draws_lots(uint16_t const* tval) {
		auto const code = code_of(tval);
		if(code == effect::remove_random_military_reforms || code == effect::remove_random_economic_reforms)
			return true;
		if(code < effect::first_scope_code)
			return false;
		if(picks_one(tval) || code == effect::random_list_scope || code == effect::random_scope || code == effect::random_by_modifier_scope)
			return true;
		return draws_lots_inside(tval);
	}
	static bool draws_lots_inside(uint16_t const* tval) {
		bool found = false;
		for_each_inside(tval, [&](uint16_t const* inner) { found = found || draws_lots(inner); });
		return found;
	}

	bool meets_limit(uint16_t const* tval, int32_t slot, int32_t this_slot, int32_t from_slot) {
		return !has_limit(tval) || slot == -1 || moment == effect_moment::past
			|| trigger::evaluate(ws, trigger::payload(tval[2]).tr_id, slot, this_slot, from_slot);
	}

	// Of a random scope, in percent
	float chance_of(uint16_t const* tval, effect_target const& on) {
		if(code_of(tval) == effect::random_scope)
			return float(tval[2]);
		return trigger::evaluate_multiplicative_modifier(ws, dcon::value_modifier_key{ dcon::value_modifier_key::value_base_t(tval[2]) },
				on.slot, on.this_slot, on.from_slot);
	}

	// How many numbers the lots of an effect use up: those after it are drawn with the next ones
	uint32_t numbers_used(uint16_t const* tval, effect_target& on) {
		auto const code = code_of(tval);
		if(code < effect::first_scope_code)
			return draws_lots(tval) ? uint32_t(tval[1]) : uint32_t(0);
		if(code == effect::random_list_scope) {
			auto left = int32_t(rng::get_random(ws, on.r_lo, on.r_hi) % std::max(uint32_t(tval[2]), uint32_t(1)));
			uint32_t used = 0;
			for_each_outcome(tval, [&](int32_t weight, uint16_t const* outcome) {
				bool const not_yet = left >= 0;
				left -= weight;
				if(not_yet && left < 0) {
					effect_target drawn{ on.slot, on.this_slot, on.from_slot, on.r_lo, on.r_hi + 1, false };
					used = 1 + numbers_used(outcome, drawn);
				}
			});
			return used;
		}
		if(code != effect::if_scope && code != effect::else_if_scope && !draws_lots(tval))
			return 0;
		std::vector<effect_target> reached;
		std::vector<int32_t> left_out;
		return expand(tval, on, reached, left_out);
	}
	uint32_t numbers_used_inside(uint16_t const* tval, effect_target on) {
		if(!draws_lots_inside(tval))
			return 0;
		uint32_t used = 0;
		for_each_inside(tval, [&](uint16_t const* inner) {
			auto const more = numbers_used(inner, on);
			used += more;
			on.r_lo += more;
		});
		return used;
	}

	// All those that a scope looks at, in the order of the game. Returns whether the game also tests the limit of that scope
	bool look_around(uint16_t const* tval, int32_t slot, std::vector<int32_t>& found) {
		auto const code = code_of(tval);

		auto const add_nation = [&](dcon::nation_id n) {
			if(n)
				found.push_back(trigger::to_generic(n));
		};
		auto const add_province = [&](dcon::province_id p) {
			if(p)
				found.push_back(trigger::to_generic(p));
		};
		auto const add_state = [&](dcon::state_instance_id s) {
			if(s)
				found.push_back(trigger::to_generic(s));
		};
		auto const holder_of = [&](dcon::national_identity_id tag) {
			return ws.world.national_identity_get_nation_from_identity_holder(tag);
		};

		if(auto const home = home_of_pops(code); home != target_kind::none) {
			auto const strata = strata_in(code);
			auto const type = names_a_pop_type(code) ? named_in(tval).popt_id : dcon::pop_type_id{};
			auto const add_pops = [&](dcon::province_id p) {
				for(auto location : ws.world.province_get_pop_location(p)) {
					auto const pop = location.get_pop().id;
					auto const its_type = ws.world.pop_get_poptype(pop);
					if((!type || its_type == type) && (strata == -1 || int32_t(ws.world.pop_type_get_strata(its_type)) == strata))
						found.push_back(trigger::to_generic(pop));
				}
			};
			if(home == target_kind::nation) {
				for(auto owned : ws.world.nation_get_province_ownership(trigger::to_nation(slot)))
					add_pops(owned.get_province().id);
			} else if(home == target_kind::state) {
				province::for_each_province_in_state_instance(ws, trigger::to_state(slot), add_pops);
			} else {
				add_pops(trigger::to_prov(slot));
			}
			return true;
		}

		switch(code) {
		case effect::x_neighbor_province_scope:
		case effect::x_empty_neighbor_province_scope: {
			auto const here = trigger::to_prov(slot);
			for(auto adjacency : ws.world.province_get_province_adjacency(here)) {
				auto other = adjacency.get_connected_provinces(0).id;
				if(other == here)
					other = adjacency.get_connected_provinces(1).id;
				if(bool(ws.world.province_get_nation_from_province_ownership(other)) == (code == effect::x_neighbor_province_scope))
					found.push_back(trigger::to_generic(other));
			}
			return true;
		}
		case effect::x_neighbor_province_scope_nation:
		case effect::x_empty_neighbor_province_scope_nation:
			for(auto other : effect::country_get_province_adjacency(ws, trigger::to_nation(slot))) {
				if(bool(ws.world.province_get_nation_from_province_ownership(other)) == (code == effect::x_neighbor_province_scope_nation))
					found.push_back(trigger::to_generic(other));
			}
			return true;
		case effect::x_neighbor_country_scope: {
			auto const here = trigger::to_nation(slot);
			for(auto adjacency : ws.world.nation_get_nation_adjacency(here)) {
				auto other = adjacency.get_connected_nations(0).id;
				if(other == here)
					other = adjacency.get_connected_nations(1).id;
				found.push_back(trigger::to_generic(other));
			}
			return true;
		}
		case effect::x_country_scope:
		case effect::x_country_scope_nation:
			for(auto n : ws.world.in_nation) {
				if(n.get_owned_province_count() != 0)
					found.push_back(trigger::to_generic(n.id));
			}
			return true;
		case effect::x_event_country_scope: // these also find the nations that no longer exist
			for(auto n : ws.world.in_nation)
				found.push_back(trigger::to_generic(n.id));
			return true;
		case effect::x_event_country_scope_nation:
			for(auto n : ws.world.in_nation) {
				if(trigger::to_generic(n.id) != slot)
					found.push_back(trigger::to_generic(n.id));
			}
			return true;
		case effect::x_decision_country_scope:
			for(auto n : ws.world.in_nation) {
				if(n.get_owned_province_count() != 0)
					found.push_back(trigger::to_generic(n.id));
			}
			return true;
		case effect::x_decision_country_scope_nation:
			for(auto n : ws.world.in_nation) {
				if(trigger::to_generic(n.id) != slot && n.get_owned_province_count() != 0)
					found.push_back(trigger::to_generic(n.id));
			}
			return true;
		case effect::x_greater_power_scope:
			for(auto const& n : ws.great_nations)
				found.push_back(trigger::to_generic(n.nation));
			return true;
		case effect::x_substate_scope:
			for(auto subject : ws.world.nation_get_overlord_as_ruler(trigger::to_nation(slot))) {
				if(ws.world.nation_get_is_substate(subject.get_subject().id))
					found.push_back(trigger::to_generic(subject.get_subject().id));
			}
			return true;
		case effect::x_core_scope_province:
			for(auto core : ws.world.province_get_core(trigger::to_prov(slot)))
				add_nation(holder_of(core.get_identity().id));
			return true;
		case effect::x_owned_scope_nation:
			for(auto owned : ws.world.nation_get_province_ownership(trigger::to_nation(slot)))
				found.push_back(trigger::to_generic(owned.get_province().id));
			return true;
		case effect::x_owned_scope_state:
			province::for_each_province_in_state_instance(ws, trigger::to_state(slot), add_province);
			return true;
		case effect::x_core_scope:
			for(auto core : ws.world.national_identity_get_core(ws.world.nation_get_identity_from_identity_holder(trigger::to_nation(slot))))
				found.push_back(trigger::to_generic(core.get_province().id));
			return true;
		case effect::x_state_scope:
			for(auto owned : ws.world.nation_get_state_ownership(trigger::to_nation(slot)))
				found.push_back(trigger::to_generic(owned.get_state().id));
			return true;
		case effect::region_scope:
			for(auto member : ws.world.state_definition_get_abstract_state_membership(named_in(tval).state_id))
				found.push_back(trigger::to_generic(member.get_province().id));
			return true;
		case effect::region_proper_scope:
			for(auto member : ws.world.region_get_region_membership(named_in(tval).reg_id))
				found.push_back(trigger::to_generic(member.get_province().id));
			return true;
		case effect::tag_scope:
			add_nation(holder_of(named_in(tval).tag_id));
			return true;
		case effect::integer_scope:
			add_province(named_in(tval).prov_id);
			return true;

		case effect::owner_scope_state:
		case effect::country_scope_state:
			add_nation(ws.world.state_instance_get_nation_from_state_ownership(trigger::to_state(slot)));
			return false;
		case effect::owner_scope_province:
			add_nation(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(slot)));
			return false;
		case effect::controller_scope:
			add_nation(ws.world.province_get_nation_from_province_control(trigger::to_prov(slot)));
			return false;
		case effect::country_scope_pop:
			add_nation(nations::owner_of_pop(ws, trigger::to_pop(slot)));
			return false;
		case effect::overlord_scope:
			add_nation(ws.world.overlord_get_ruler(ws.world.nation_get_overlord_as_subject(trigger::to_nation(slot))));
			return false;
		case effect::sphere_owner_scope:
			add_nation(ws.world.nation_get_in_sphere_of(trigger::to_nation(slot)));
			return false;
		case effect::cultural_union_scope: {
			auto const culture = ws.world.nation_get_primary_culture(trigger::to_nation(slot));
			auto const group = ws.world.culture_get_group_from_culture_group_membership(culture);
			add_nation(holder_of(ws.world.culture_group_get_identity_from_cultural_union_of(group)));
			return false;
		}
		case effect::independence_scope:
			add_nation(holder_of(ws.world.rebel_faction_get_defection_target(trigger::to_rebel(slot))));
			return false;
		case effect::flashpoint_tag_scope:
			add_nation(holder_of(ws.world.state_instance_get_flashpoint_tag(trigger::to_state(slot))));
			return false;
		case effect::location_scope:
			add_province(ws.world.pop_get_province_from_pop_location(trigger::to_pop(slot)));
			return false;
		case effect::capital_scope:
			add_province(ws.world.nation_get_capital(trigger::to_nation(slot)));
			return false;
		case effect::capital_scope_province:
			add_province(ws.world.nation_get_capital(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(slot))));
			return false;
		case effect::sea_zone_scope:
			for(auto adjacency : ws.world.province_get_province_adjacency(trigger::to_prov(slot))) {
				for(uint32_t i = 0; i < 2 && found.empty(); ++i) {
					auto const other = adjacency.get_connected_provinces(i).id;
					if(other.index() >= ws.province_definitions.first_sea_province.index())
						add_province(other);
				}
			}
			return false;
		case effect::state_scope_province:
			add_state(ws.world.province_get_state_membership(trigger::to_prov(slot)));
			return false;
		case effect::state_scope_pop:
			add_state(ws.world.province_get_state_membership(ws.world.pop_get_province_from_pop_location(trigger::to_pop(slot))));
			return false;
		case effect::crisis_state_scope:
			add_state(ws.crisis_state_instance);
			return false;
		default:
			return false;
		}
	}

	// Goes into a scope as the game does: who is reached, who was looked at but does not meet its limit, and how many numbers the
	// lots there use up
	uint32_t expand(uint16_t const* tval, effect_target& on, std::vector<effect_target>& reached, std::vector<int32_t>& left_out) {
		auto const code = code_of(tval);
		auto const act_on = [&](int32_t slot, int32_t this_slot, int32_t from_slot, uint32_t used) {
			reached.push_back(effect_target{ slot, this_slot, from_slot, on.r_lo, on.r_hi + used, false });
			return numbers_used_inside(tval, reached.back());
		};
		auto const act_on_unknown = [&]() {
			reached.push_back(effect_target{ -1, on.this_slot, on.from_slot, on.r_lo, on.r_hi, false });
			return uint32_t(0);
		};

		switch(code) {
		case effect::generic_scope:
			return act_on(on.slot, on.this_slot, on.from_slot, 0);
		case effect::if_scope:
		case effect::else_if_scope: {
			if(code == effect::if_scope)
				on.condition_met = false;
			if(on.condition_met || !meets_limit(tval, on.slot, on.this_slot, on.from_slot))
				return 0;
			on.condition_met = moment != effect_moment::past || !has_limit(tval);
			return act_on(on.slot, on.this_slot, on.from_slot, 0);
		}
		case effect::from_bounce_scope:
			return meets_limit(tval, on.slot, on.this_slot, on.slot) ? act_on(on.slot, on.this_slot, on.slot, 1) : uint32_t(0);
		case effect::this_bounce_scope:
			return meets_limit(tval, on.slot, on.slot, on.from_slot) ? act_on(on.slot, on.slot, on.from_slot, 1) : uint32_t(0);
		case effect::this_scope_nation:
		case effect::this_scope_state:
		case effect::this_scope_province:
		case effect::this_scope_pop:
			return act_on(on.this_slot, on.this_slot, on.from_slot, 0);
		case effect::from_scope_nation:
		case effect::from_scope_state:
		case effect::from_scope_province:
		case effect::from_scope_pop:
			return act_on(on.from_slot, on.this_slot, on.from_slot, 0);
		case effect::random_scope:
		case effect::random_by_modifier_scope: {
			bool const happens = float(int32_t(rng::get_random(ws, on.r_lo, on.r_hi) % 100)) < chance_of(tval, on);
			auto const used = act_on(on.slot, on.this_slot, on.from_slot, 1);
			return happens ? 1 + used : uint32_t(1);
		}
		case effect::middle_strata_scope_province:
			return 0; // the game finds these POPs, and then does nothing with them
		default:
			break;
		}

		if(on.slot == -1 && looks_around(code))
			return act_on_unknown();
		if(moment == effect_moment::past && (picks_one(tval) || has_limit(tval)) && code != effect::tag_scope && code != effect::integer_scope)
			return act_on_unknown();

		std::vector<int32_t> found;
		bool const tests_limit = look_around(tval, on.slot, found);
		std::vector<int32_t> chosen;
		for(auto slot : found) {
			if(!tests_limit || meets_limit(tval, slot, on.this_slot, on.from_slot))
				chosen.push_back(slot);
			else
				left_out.push_back(slot);
		}

		if(picks_one(tval)) {
			if(chosen.empty())
				return 0;
			if(moment == effect_moment::possible && chosen.size() > 1)
				return act_on_unknown();
			return 1 + act_on(chosen[rng::get_random(ws, on.r_lo, on.r_hi) % chosen.size()], on.this_slot, on.from_slot, 1);
		}
		uint32_t used = 0;
		for(auto slot : chosen)
			used += act_on(slot, on.this_slot, on.from_slot, used);
		return used;
	}

	//
	// The headings
	//

	static std::string percent(float chance) {
		auto const whole = int32_t(chance + 0.5f);
		return whole > 0 ? std::to_string(whole) + "%" : std::string("Less than 1%");
	}
	// "The Russian Empire", but "Every province of the Russian Empire"
	static std::string within_a_phrase(std::string name) {
		if(name.compare(0, 4, "The ") == 0)
			name[0] = 't';
		return name;
	}
	// "A, B and C", or "A, B, C and 9 other nations"
	static std::string join_names(std::vector<std::string> const& names, size_t others, std::string const& what) {
		std::string result;
		for(size_t i = 0; i < names.size(); ++i) {
			if(i != 0)
				result += others == 0 && i + 1 == names.size() ? " and " : ", ";
			result += i != 0 ? within_a_phrase(names[i]) : names[i];
		}
		if(others != 0)
			result += " and " + std::to_string(others) + " other " + what + (others != 1 ? "s" : "");
		return result;
	}
	static void keep_different(std::vector<int32_t>& v) {
		std::sort(v.begin(), v.end());
		v.erase(std::unique(v.begin(), v.end()), v.end());
	}
	static bool nothing_in_common(std::vector<int32_t> const& a, std::vector<int32_t> const& b) {
		return std::none_of(a.begin(), a.end(), [&](int32_t i) { return std::find(b.begin(), b.end(), i) != b.end(); });
	}

	std::string name_of(target_kind kind, int32_t slot) {
		switch(kind) {
		case target_kind::nation:
			return text::get_name_as_string(ws, trigger::to_nation(slot));
		case target_kind::province:
			return text::produce_simple_string(ws, ws.world.province_get_name(trigger::to_prov(slot)));
		case target_kind::state:
			return text::get_dynamic_state_name(ws, trigger::to_state(slot));
		default:
			return std::string();
		}
	}

	// Those whom the lots or the conditions do not tell
	std::string unknown_heading(uint16_t const* tval) {
		if(falls_on_the_owner(code_of(tval)))
			return "Its owner";
		bool const one = picks_one(tval);
		bool const some = has_limit(tval);
		switch(code_of(tval)) {
		case effect::this_scope_nation:
			return "This country";
		case effect::this_scope_state:
			return "This state";
		case effect::this_scope_province:
			return "This province";
		case effect::this_scope_pop:
			return "These POPs";
		case effect::from_scope_nation:
			return "The other country";
		case effect::from_scope_state:
			return "The other state";
		case effect::from_scope_province:
			return "The other province";
		case effect::from_scope_pop:
			return "The other POPs";
		case effect::x_country_scope:
		case effect::x_country_scope_nation:
		case effect::x_event_country_scope:
		case effect::x_event_country_scope_nation:
		case effect::x_decision_country_scope:
		case effect::x_decision_country_scope_nation:
			return one ? "Another nation" : "Some nations";
		case effect::x_greater_power_scope:
			return one ? "A great power" : "Some of the great powers";
		case effect::x_neighbor_country_scope:
			return one ? "One of its neighbors" : (some ? "Some of its neighbors" : "All its neighbors");
		case effect::x_substate_scope:
			return one ? "One of its substates" : (some ? "Some of its substates" : "All its substates");
		case effect::x_core_scope_province:
			return one ? "A nation with a core there" : (some ? "Some of the nations with a core there" : "All the nations with a core there");
		case effect::x_owned_scope_nation:
		case effect::x_owned_scope_state:
			return one ? "One of its provinces" : (some ? "Some of its provinces" : "All its provinces");
		case effect::x_core_scope:
			return one ? "One of its core provinces" : (some ? "Some of its core provinces" : "All its core provinces");
		case effect::x_neighbor_province_scope:
		case effect::x_neighbor_province_scope_nation:
			return one ? "A neighboring province" : (some ? "Some of the neighboring provinces" : "All the neighboring provinces");
		case effect::x_empty_neighbor_province_scope:
		case effect::x_empty_neighbor_province_scope_nation:
			return one ? "An uncolonized province nearby" : "The uncolonized provinces nearby";
		case effect::x_state_scope:
			return one ? "One of its states" : (some ? "Some of its states" : "All its states");
		case effect::region_scope:
		case effect::region_proper_scope:
			return "Some provinces";
		case effect::x_pop_scope_nation:
		case effect::x_pop_scope_state:
		case effect::x_pop_scope_province:
			return one ? "One of its POPs" : (some ? "Some of its POPs" : "Its whole population");
		case effect::poor_strata_scope_nation:
		case effect::poor_strata_scope_state:
		case effect::poor_strata_scope_province:
			return some ? "Some of the poor" : "The poor";
		case effect::middle_strata_scope_nation:
		case effect::middle_strata_scope_state:
		case effect::middle_strata_scope_province:
			return some ? "Some of the middle class" : "The middle class";
		case effect::rich_strata_scope_nation:
		case effect::rich_strata_scope_state:
		case effect::rich_strata_scope_province:
			return some ? "Some of the rich" : "The rich";
		case effect::pop_type_scope_nation:
		case effect::pop_type_scope_state:
		case effect::pop_type_scope_province:
			return (some ? "Some " : "") + text::produce_simple_string(ws, ws.world.pop_type_get_name(named_in(tval).popt_id));
		case effect::owner_scope_state:
		case effect::owner_scope_province:
		case effect::country_scope_state:
			return "Its owner";
		case effect::controller_scope:
			return "Its occupier";
		case effect::country_scope_pop:
			return "Their country";
		case effect::overlord_scope:
			return "Its overlord";
		case effect::sphere_owner_scope:
			return "Its sphere leader";
		case effect::cultural_union_scope:
			return "The nation of its cultural union";
		case effect::independence_scope:
			return "The new nation";
		case effect::flashpoint_tag_scope:
			return "The nation that wants it";
		case effect::location_scope:
			return "Their province";
		case effect::capital_scope:
		case effect::capital_scope_province:
			return "Its capital";
		case effect::sea_zone_scope:
			return "The sea next to it";
		case effect::state_scope_province:
			return "Its state";
		case effect::state_scope_pop:
			return "Their state";
		default:
			return "The others";
		}
	}

	// All the members of a scope together
	std::string everybody_in(uint16_t const* tval, std::vector<effect_target> const& on, bool nested, bool but_the_player) {
		std::string what;
		auto whose = target_kind::nation;
		switch(code_of(tval)) {
		case effect::x_country_scope:
		case effect::x_country_scope_nation:
		case effect::x_event_country_scope:
		case effect::x_decision_country_scope:
			return but_the_player ? "Every other nation" : "Every nation";
		case effect::x_event_country_scope_nation:
		case effect::x_decision_country_scope_nation:
			return "Every other nation";
		case effect::x_greater_power_scope:
			return but_the_player ? "The other great powers" : "The great powers";
		case effect::x_neighbor_country_scope:
			what = "Every neighbor";
			break;
		case effect::x_substate_scope:
			what = "Every substate";
			break;
		case effect::x_owned_scope_nation:
			what = "Every province";
			break;
		case effect::x_owned_scope_state:
			what = "Every province";
			whose = target_kind::state;
			break;
		case effect::x_core_scope:
			what = "Every core province";
			break;
		case effect::x_state_scope:
			what = "Every state";
			break;
		default:
			return std::string();
		}
		if(nested || on.size() != 1 || on.front().slot == -1)
			return what;
		return what + " of " + within_a_phrase(name_of(whose, on.front().slot));
	}

	std::string pops_heading(uint16_t const* tval, std::vector<effect_target> const& on, std::vector<int32_t> const& slots,
			std::vector<int32_t> const& left_out, bool nested) {
		auto const code = code_of(tval);

		float size = 0.0f;
		for(auto s : slots)
			size += ws.world.pop_get_size(trigger::to_pop(s));
		auto const people = " (" + text::prettify(int64_t(size)) + " people)";

		auto const type_name = [&](int32_t s) {
			return text::produce_simple_string(ws, ws.world.pop_type_get_name(ws.world.pop_get_poptype(trigger::to_pop(s))));
		};
		auto const culture_name = [&](int32_t s) {
			return text::produce_simple_string(ws, ws.world.culture_get_name(ws.world.pop_get_culture(trigger::to_pop(s))));
		};
		auto const religion_name = [&](int32_t s) {
			return text::produce_simple_string(ws, ws.world.religion_get_name(ws.world.pop_get_religion(trigger::to_pop(s))));
		};

		if(slots.size() == 1) {
			auto const home = ws.world.pop_get_province_from_pop_location(trigger::to_pop(slots.front()));
			return culture_name(slots.front()) + " " + type_name(slots.front())
				+ (nested ? std::string() : " in " + within_a_phrase(name_of(target_kind::province, trigger::to_generic(home)))) + people;
		}

		std::string place;
		auto const home = home_of_pops(code);
		if(!nested && on.size() == 1 && on.front().slot != -1 && home != target_kind::none)
			place = (home == target_kind::nation ? " of " : " in ") + within_a_phrase(name_of(home, on.front().slot));

		// one name for each of the different traits: up to three of them, so that the heading stays short
		auto const traits_of = [&](std::vector<int32_t> const& pops, auto const& trait) {
			std::vector<int32_t> result;
			for(auto s : pops)
				result.push_back(int32_t(trait(trigger::to_pop(s)).id.index()));
			keep_different(result);
			return result;
		};
		auto const told_apart_by = [&](auto const& trait, auto const& name) {
			auto const theirs = traits_of(slots, trait);
			if(theirs.size() > 3 || !nothing_in_common(theirs, traits_of(left_out, trait)))
				return std::string();
			std::vector<std::string> names;
			for(auto t : theirs) {
				auto const member = std::find_if(slots.begin(), slots.end(), [&](int32_t s) { return int32_t(trait(trigger::to_pop(s)).id.index()) == t; });
				names.push_back(name(*member));
			}
			return join_names(names, 0, std::string());
		};
		auto const type_of = [&](dcon::pop_id p) { return ws.world.pop_get_poptype(p); };
		auto const culture_of = [&](dcon::pop_id p) { return ws.world.pop_get_culture(p); };
		auto const religion_of = [&](dcon::pop_id p) { return ws.world.pop_get_religion(p); };
		auto const strata_of = [&](int32_t s) {
			return int32_t(ws.world.pop_type_get_strata(ws.world.pop_get_poptype(trigger::to_pop(s))));
		};

		static constexpr char const* whole_class[] = { "The poor", "The middle class", "The rich" };
		static constexpr char const* of_the_class[] = { "Poor ", "Middle-class ", "Rich " };
		auto strata = strata_in(code);
		if(strata == -1 && !names_a_pop_type(code) && !left_out.empty()) { // a limit that asks for one class only?
			auto const first = strata_of(slots.front());
			if(std::all_of(slots.begin(), slots.end(), [&](int32_t s) { return strata_of(s) == first; })
				&& std::none_of(left_out.begin(), left_out.end(), [&](int32_t s) { return strata_of(s) == first; }))
				return whole_class[std::clamp(first, 0, 2)] + place + people;
		}
		strata = std::min(strata, 2);

		auto const everybody = names_a_pop_type(code) ? type_name(slots.front())
			: (strata != -1 ? std::string(whole_class[strata]) : std::string("The whole population"));
		if(left_out.empty())
			return everybody + place + people;

		auto const kind = strata != -1 ? std::string(of_the_class[strata]) : std::string();
		auto const noun = names_a_pop_type(code) ? type_name(slots.front()) : std::string("POPs");
		if(!names_a_pop_type(code)) {
			if(auto const types = told_apart_by(type_of, type_name); !types.empty())
				return types + place + people;
		}
		if(auto const cultures = told_apart_by(culture_of, culture_name); !cultures.empty())
			return kind + cultures + " " + noun + place + people;
		auto const accepted = [&](int32_t s) { return bool(ws.world.pop_get_is_primary_or_accepted_culture(trigger::to_pop(s))); };
		if(std::none_of(slots.begin(), slots.end(), accepted) && std::all_of(left_out.begin(), left_out.end(), accepted))
			return kind + noun + " without an accepted culture" + place + people;
		if(std::all_of(slots.begin(), slots.end(), accepted) && std::none_of(left_out.begin(), left_out.end(), accepted))
			return kind + noun + " of the accepted cultures" + place + people;
		if(auto const religions = told_apart_by(religion_of, religion_name); !religions.empty())
			return kind + religions + " " + noun + place + people;
		if(strata != -1)
			return "Some of the " + std::string(whole_class[strata] + 4) + place + people;
		return "Some " + noun + place + people;
	}

	std::string heading_of(uint16_t const* tval, std::vector<effect_target> const& on, std::vector<effect_target> const& reached,
			std::vector<int32_t> left_out, target_kind kind, bool nested) {
		auto const code = code_of(tval);

		std::vector<int32_t> slots;
		for(auto const& t : reached)
			slots.push_back(t.slot);
		keep_different(slots);
		if(slots.front() == -1)
			return unknown_heading(tval);
		if(kind == target_kind::pop)
			return pops_heading(tval, on, slots, left_out, nested);
		keep_different(left_out);

		if(left_out.empty()) {
			if(code == effect::region_scope) {
				if(auto const region = ws.world.state_definition_get_name(named_in(tval).state_id); ws.key_is_localized(region))
					return text::produce_simple_string(ws, region);
			} else if(code == effect::region_proper_scope) {
				if(auto const region = ws.world.region_get_name(named_in(tval).reg_id); ws.key_is_localized(region))
					return text::produce_simple_string(ws, region);
			}
		}
		if(slots.size() == 1) {
			auto const name = name_of(kind, slots.front());
			return reached.size() == 1 ? name : name + " (" + std::to_string(reached.size()) + " times)";
		}

		constexpr size_t names_at_most = 4;
		if(slots.size() > names_at_most) {
			auto const player = trigger::to_generic(ws.local_player_nation);
			if(kind == target_kind::nation) { // whatever the script looks at, these have a name of their own
				std::vector<int32_t> powers;
				for(auto const& n : ws.great_nations)
					powers.push_back(trigger::to_generic(n.nation));
				keep_different(powers);
				if(slots == powers)
					return "The great powers";
				powers.erase(std::remove(powers.begin(), powers.end(), player), powers.end());
				if(slots == powers)
					return "The other great powers";
			}
			bool const but_the_player = kind == target_kind::nation && left_out.size() == 1 && left_out.front() == player;
			if(left_out.empty() || but_the_player) {
				if(auto everybody = everybody_in(tval, on, nested, but_the_player); !everybody.empty())
					return everybody;
			}
		}

		// the best known ones first
		auto const comes_before = [&](int32_t a, int32_t b) {
			if(kind == target_kind::nation) {
				auto const rank_a = ws.world.nation_get_rank(trigger::to_nation(a));
				auto const rank_b = ws.world.nation_get_rank(trigger::to_nation(b));
				return rank_a != rank_b ? rank_a < rank_b : a < b;
			}
			auto const people_in = [&](int32_t s) {
				return kind == target_kind::province ? ws.world.province_get_demographics(trigger::to_prov(s), demographics::total)
					: ws.world.state_instance_get_demographics(trigger::to_state(s), demographics::total);
			};
			auto const people_a = people_in(a);
			auto const people_b = people_in(b);
			return people_a != people_b ? people_a > people_b : a < b;
		};
		std::sort(slots.begin(), slots.end(), comes_before);
		size_t const shown = slots.size() > names_at_most ? names_at_most - 1 : slots.size();
		std::vector<std::string> names;
		for(size_t i = 0; i < shown; ++i)
			names.push_back(name_of(kind, slots[i]));
		return join_names(names, slots.size() - shown,
				kind == target_kind::nation ? "nation" : (kind == target_kind::state ? "state" : "province"));
	}

	//
	// The lines
	//

	static effect_target what_they_share(std::vector<effect_target> const& on) {
		auto common = on.front();
		for(auto const& t : on) {
			if(t.slot != common.slot)
				common.slot = -1;
			if(t.this_slot != common.this_slot)
				common.this_slot = -1;
			if(t.from_slot != common.from_slot)
				common.from_slot = -1;
		}
		return common;
	}

	// Scripts often take away a modifier that is not there
	bool ends_nothing(uint16_t const* tval, std::vector<effect_target> const& on) {
		auto const code = code_of(tval);
		if(code != effect::remove_country_modifier && code != effect::remove_province_modifier && code != effect::remove_province_modifier_state)
			return false;
		if(moment == effect_moment::past)
			return true; // nobody knows any more
		auto const modifier = trigger::payload(tval[1]).mod_id;
		bool found = false;
		auto const look_at_province = [&](dcon::province_id p) {
			for(auto const& m : ws.world.province_get_current_modifiers(p))
				found = found || m.mod_id == modifier;
		};
		for(auto const& t : on) {
			if(t.slot == -1) {
				found = true;
			} else if(code == effect::remove_country_modifier) {
				for(auto const& m : ws.world.nation_get_current_modifiers(trigger::to_nation(t.slot)))
					found = found || m.mod_id == modifier;
			} else if(code == effect::remove_province_modifier) {
				look_at_province(trigger::to_prov(t.slot));
			} else {
				province::for_each_province_in_state_instance(ws, trigger::to_state(t.slot), look_at_province);
			}
		}
		return !found;
	}

	effect_line under_the_owner(effect_line&& line, std::vector<effect_target> const& provinces, bool nested) {
		std::vector<effect_target> owners;
		for(auto const& t : provinces) {
			auto owner = t;
			if(t.slot != -1)
				owner.slot = trigger::to_generic(ws.world.province_get_nation_from_province_ownership(trigger::to_prov(t.slot)));
			owners.push_back(owner);
		}
		effect_line group;
		group.heading = heading_of(line.tval, provinces, owners, std::vector<int32_t>{}, target_kind::nation, nested);
		group.by_name = true;
		group.one_name = owners.front().slot != -1 && different_slots(owners).size() == 1;
		group.inside.push_back(std::move(line));
		return group;
	}

	void add_inside(uint16_t const* tval, std::vector<effect_target>& on, target_kind kind, bool nested, std::vector<effect_line>& lines) {
		for_each_inside(tval, [&](uint16_t const* inner) { add_effect(inner, on, kind, nested, lines); });
	}

	void add_effect(uint16_t const* tval, std::vector<effect_target>& on, target_kind kind, bool nested, std::vector<effect_line>& lines) {
		auto const code = code_of(tval);

		if(code < effect::first_scope_code) {
			if((!is_script_note(code) || ws.cheat_data.show_province_id_tooltip) && !ends_nothing(tval, on)) {
				effect_line line;
				line.tval = tval;
				line.on = what_they_share(on);
				lines.push_back(falls_on_the_owner(code) ? under_the_owner(std::move(line), on, nested) : std::move(line));
			}
			for(auto& t : on)
				t.r_lo += numbers_used(tval, t);
			return;
		}

		if(code == effect::random_list_scope) {
			effect_line list;
			list.heading = "One of the following";
			list.one_of = true;
			for_each_outcome(tval, [&](int32_t weight, uint16_t const* outcome) {
				if(weight <= 0)
					return;
				std::vector<effect_target> drawn;
				for(auto const& t : on)
					drawn.push_back(effect_target{ t.slot, t.this_slot, t.from_slot, t.r_lo, t.r_hi + 1, false });
				effect_line one;
				one.heading = percent(100.0f * float(weight) / float(std::max(int32_t(tval[2]), 1))) + " chance of";
				add_effect(outcome, drawn, kind, nested, one.inside);
				list.inside.push_back(std::move(one));
			});
			lines.push_back(std::move(list));
			for(auto& t : on)
				t.r_lo += numbers_used(tval, t);
			return;
		}

		float lowest_chance = 100.0f;
		float highest_chance = 0.0f;
		if(code == effect::random_scope || code == effect::random_by_modifier_scope) {
			for(auto const& t : on) {
				auto const chance = std::clamp(chance_of(tval, t), 0.0f, 100.0f);
				lowest_chance = std::min(lowest_chance, chance);
				highest_chance = std::max(highest_chance, chance);
			}
		}

		std::vector<effect_target> reached;
		std::vector<int32_t> left_out;
		for(auto& t : on)
			t.r_lo += expand(tval, t, reached, left_out);

		if(code == effect::x_event_country_scope || code == effect::x_event_country_scope_nation) { // nothing to see on a nation that is gone
			auto const is_gone = [&](int32_t slot) {
				return slot != -1 && ws.world.nation_get_owned_province_count(trigger::to_nation(slot)) == 0;
			};
			reached.erase(std::remove_if(reached.begin(), reached.end(), [&](effect_target const& t) { return is_gone(t.slot); }), reached.end());
			left_out.erase(std::remove_if(left_out.begin(), left_out.end(), is_gone), left_out.end());
		}
		if(reached.empty())
			return;

		effect_line group;
		auto const kind_there = kind_of(code);
		if(code == effect::random_scope || code == effect::random_by_modifier_scope) {
			if(highest_chance <= 0.0f)
				return;
			if(lowest_chance >= 100.0f)
				return add_inside(tval, reached, kind, nested, lines);
			group.heading = (percent(lowest_chance) == percent(highest_chance) ? std::string() : percent(lowest_chance) + " to ")
				+ percent(highest_chance) + " chance of";
			add_inside(tval, reached, kind, nested, group.inside);
		} else if(kind_there == target_kind::none) {
			if(moment == effect_moment::past && has_limit(tval)) {
				group.heading = "In some cases";
				add_inside(tval, reached, kind, nested, group.inside);
			} else if(reached.size() == on.size() || kind == target_kind::none) {
				return add_inside(tval, reached, kind, nested, lines);
			} else { // only some of them meet the condition
				std::vector<effect_target> const nobody{};
				group.heading = kind == target_kind::pop ? pops_heading(tval, nobody, different_slots(reached), others_than(reached, on), true)
					: heading_of(tval, nobody, reached, std::vector<int32_t>{}, kind, true);
				group.by_name = true;
				add_inside(tval, reached, kind, true, group.inside);
			}
		} else {
			bool const is_this = code == effect::this_scope_nation || code == effect::this_scope_state || code == effect::this_scope_province
				|| code == effect::this_scope_pop;
			bool const same_one = on.size() == 1 && reached.size() == 1 && on.front().slot != -1 && reached.front().slot == on.front().slot
				&& (kind == kind_there || (kind == target_kind::none && is_this));
			if(same_one)
				return add_inside(tval, reached, kind_there, nested, lines);
			group.heading = heading_of(tval, on, reached, left_out, kind_there, nested);
			group.by_name = true;
			group.one_name = kind_there != target_kind::pop && reached.front().slot != -1 && different_slots(reached).size() == 1;
			add_inside(tval, reached, kind_there, true, group.inside);
		}
		lines.push_back(std::move(group));
	}

	static std::vector<int32_t> different_slots(std::vector<effect_target> const& targets) {
		std::vector<int32_t> slots;
		for(auto const& t : targets)
			slots.push_back(t.slot);
		keep_different(slots);
		return slots;
	}
	static std::vector<int32_t> others_than(std::vector<effect_target> const& some, std::vector<effect_target> const& all) {
		auto const those = different_slots(some);
		auto others = different_slots(all);
		others.erase(std::remove_if(others.begin(), others.end(), [&](int32_t s) { return std::binary_search(those.begin(), those.end(), s); }), others.end());
		return others;
	}

	void write_effect(effect_line const& line, text::layout_base& layout, int32_t indentation) {
		effect_functions[code_of(line.tval)](ws, line.tval, layout, line.on.slot, line.on.this_slot, line.on.from_slot, line.on.r_lo,
				line.on.r_hi, indentation);
	}

	// Takes out what has nothing to tell to the player, and joins what is said about the same ones
	void tidy(std::vector<effect_line>& lines, text::layout_parameters const& like) {
		std::vector<effect_line> kept;
		auto const keep = [&](effect_line&& line) {
			if(!kept.empty() && line.by_name && kept.back().by_name && kept.back().heading == line.heading) {
				for(auto& more : line.inside)
					kept.back().inside.push_back(std::move(more));
			} else {
				kept.push_back(std::move(line));
			}
		};
		for(auto& line : lines) {
			if(line.tval) {
				text::layout trial;
				auto writes_there = text::create_endless_layout(ws, trial, like);
				write_effect(line, writes_there, 0);
				if(!trial.contents.empty())
					kept.push_back(std::move(line));
				continue;
			}
			tidy(line.inside, like);
			if(line.inside.empty())
				continue;
			bool const only_a_detour = line.by_name // such as the owner of a province that is only there to find that owner
				&& std::all_of(line.inside.begin(), line.inside.end(), [](effect_line const& l) { return l.one_name; });
			if(only_a_detour || (line.one_of && line.inside.size() == 1)) {
				std::vector<effect_line> only = std::move(line.inside);
				for(auto& l : only)
					keep(std::move(l));
			} else {
				keep(std::move(line));
			}
		}
		lines = std::move(kept);
	}

	void write(std::vector<effect_line> const& lines, text::layout_base& layout, int32_t indentation) {
		for(auto const& line : lines) {
			if(line.tval) {
				write_effect(line, layout, indentation);
				continue;
			}
			auto box = text::open_layout_box(layout, indentation);
			text::add_to_layout_box(ws, layout, box, line.heading + ":",
					layout.fixed_parameters.color == text::text_color::black ? text::text_color::black : text::text_color::yellow);
			text::close_layout_box(layout, box);
			write(line.inside, layout, indentation + indentation_amount);
		}
	}
};

#undef EFFECT_DISPLAY_PARAMS

// Returns false when there is nothing to tell
bool describe(sys::state& state, text::layout_base& layout, dcon::effect_key k, effect_target const& root, effect_moment moment) {
	if(!k)
		return false;
	effect_reader reader{ state, moment };
	std::vector<effect_target> on{ root };
	std::vector<effect_line> lines;
	reader.add_effect(state.effect_data.data() + state.effect_data_indices[k.index() + 1], on, target_kind::none, false, lines);
	reader.tidy(lines, layout.fixed_parameters);
	reader.write(lines, layout, 0);
	return !lines.empty();
}

} // namespace effect_tooltip

void effect_description(sys::state& state, text::layout_base& layout, dcon::effect_key k, int32_t primary_slot, int32_t this_slot,
		int32_t from_slot, uint32_t r_lo, uint32_t r_hi) {
	if(!effect_tooltip::describe(state, layout, k, effect_tooltip::effect_target{ primary_slot, this_slot, from_slot, r_lo, r_hi, false }, effect_tooltip::effect_moment::next))
		text::add_line(state, layout, "no_effect");
}

void possible_effect_description(sys::state& state, text::layout_base& layout, dcon::effect_key k, int32_t primary_slot, int32_t this_slot,
		int32_t from_slot, uint32_t r_lo, uint32_t r_hi) {
	if(!effect_tooltip::describe(state, layout, k, effect_tooltip::effect_target{ primary_slot, this_slot, from_slot, r_lo, r_hi, false }, effect_tooltip::effect_moment::possible))
		text::add_line(state, layout, "no_effect");
}

bool past_effect_description(sys::state& state, text::layout_base& layout, dcon::effect_key k, int32_t primary_slot, int32_t this_slot,
		int32_t from_slot, uint32_t r_lo, uint32_t r_hi) {
	return effect_tooltip::describe(state, layout, k, effect_tooltip::effect_target{ primary_slot, this_slot, from_slot, r_lo, r_hi, false }, effect_tooltip::effect_moment::past);
}

} // namespace ui
