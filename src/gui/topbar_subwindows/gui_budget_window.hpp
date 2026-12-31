#pragma once

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "commands.hpp"
#include "construction.hpp"
#include "culture.hpp"
#include "dcon_generated.hpp"
#include "demographics.hpp"
#include "economy.hpp"
#include "economy_government.hpp"
#include "economy_stats.hpp"
#include "gui_common_elements.hpp"
#include "gui_element_types.hpp"
#include "nations.hpp"
#include "system_state.hpp"
#include "text.hpp"

// The classic budget window (country_budget), with a slider for every setting.
// The amounts follow the same formulas as budgetwindow.cpp.

namespace ui {

enum class budget_line : uint8_t {
	// lines with a slider
	poor_tax,
	middle_tax,
	rich_tax,
	tariffs_import,
	tariffs_export,
	army,
	navy,
	construction,
	education,
	administration,
	social,
	military,
	domestic_investment,
	overseas,
	// lines without a slider
	stockpile_filling,
	subsidies,
	interest,
	gold,
	diplomatic_balance,
	//
	count
};

inline constexpr size_t budget_line_count = size_t(budget_line::count);
inline constexpr size_t budget_slider_count = size_t(budget_line::overseas) + 1;

constexpr uint32_t budget_line_bit(budget_line line) {
	return uint32_t(1) << uint32_t(line);
}
template<typename... T>
constexpr uint32_t budget_line_mask(T... lines) {
	return (budget_line_bit(lines) | ...);
}

inline constexpr uint32_t budget_income_lines = budget_line_mask(budget_line::poor_tax, budget_line::middle_tax, budget_line::rich_tax, budget_line::gold);
inline constexpr uint32_t budget_expense_lines = budget_line_mask(budget_line::army, budget_line::navy, budget_line::construction, budget_line::education,
	budget_line::administration, budget_line::social, budget_line::military, budget_line::domestic_investment, budget_line::overseas,
	budget_line::stockpile_filling, budget_line::subsidies, budget_line::interest);
inline constexpr uint32_t budget_all_lines = (uint32_t(1) << uint32_t(budget_line::count)) - 1;

inline bool budget_line_is_expense(budget_line line) {
	return (budget_expense_lines & budget_line_bit(line)) != 0;
}

inline std::string_view budget_line_name(budget_line line) {
	switch(line) {
	case budget_line::poor_tax:
		return "budget_tax_poor";
	case budget_line::middle_tax:
		return "budget_tax_middle";
	case budget_line::rich_tax:
		return "budget_tax_rich";
	case budget_line::tariffs_import:
		return "alice_budget_tariffs_import";
	case budget_line::tariffs_export:
		return "alice_budget_tariffs_export";
	case budget_line::army:
		return "military_spendings_land";
	case budget_line::navy:
		return "military_spendings_naval";
	case budget_line::construction:
		return "military_spendings_projects";
	case budget_line::education:
		return "education";
	case budget_line::administration:
		return "administration";
	case budget_line::social:
		return "social_spending";
	case budget_line::military:
		return "military_spending";
	case budget_line::domestic_investment:
		return "domestic_investment_label";
	case budget_line::overseas:
		return "budget_overseas";
	case budget_line::stockpile_filling:
		return "budget_national_stockpile";
	case budget_line::subsidies:
		return "budget_industrial_subsidies";
	case budget_line::interest:
		return "interest";
	case budget_line::gold:
		return "gold";
	case budget_line::diplomatic_balance:
		return "diplomatic_balance_desc";
	default:
		return "";
	}
}

// what the slider of a line does
inline std::string_view budget_line_description(budget_line line) {
	switch(line) {
	case budget_line::poor_tax:
		return "Takes a part of the money of the poor strata every day. The more you take, the less these POPs can buy. How much of it you really collect depends on your tax efficiency and on your administration.";
	case budget_line::middle_tax:
		return "Takes a part of the money of the middle strata every day. The more you take, the less these POPs can buy. How much of it you really collect depends on your tax efficiency and on your administration.";
	case budget_line::rich_tax:
		return "Takes a part of the money of the rich strata every day. The more you take, the less these POPs can buy and invest. How much of it you really collect depends on your tax efficiency and on your administration.";
	case budget_line::tariffs_import:
		return "A tax on the goods that come from other countries. High tariffs protect your producers, but fewer goods arrive and your POPs and factories pay more for them.";
	case budget_line::tariffs_export:
		return "A tax on the goods that are sold to other countries. High tariffs keep more goods at home, but your producers sell less abroad.";
	case budget_line::army:
		return "Buys the supplies of your regiments. The lower it is, the slower they recover their organisation and replace their losses. The pay that leads POPs to become soldiers is the Military Spending slider.";
	case budget_line::navy:
		return "Buys the supplies of your ships. The lower it is, the slower they are repaired and the less organisation they recover.";
	case budget_line::construction:
		return "Pays for what you are building: regiments, ships, forts, railroads, naval bases and factories. It is the part of the treasury that can be spent on them every day: a low setting saves money but makes them slower.";
	case budget_line::education:
		return "The part of the treasury that goes to public schools every day. They raise the literacy of the POPs of your primary and accepted cultures. High spending also leads more POPs to become clergymen.";
	case budget_line::administration:
		return "The part of the treasury that pays the officials of the state every day. They extend its control over the provinces: you collect more taxes and tariffs, fight crime better and build at a lower cost.";
	case budget_line::social:
		return "The part of the treasury that is paid every day as pensions and unemployment benefits. It depends on these two social reforms: without them nothing is spent.";
	case budget_line::military:
		return "The pay of your soldiers and officers. As in the original game, the higher it is, the more POPs become soldiers and officers.";
	case budget_line::domestic_investment:
		return "The part of the treasury that is given every day to capitalists and aristocrats. They live better and invest some of it in new factories and railroads, if you are civilized and your economic policy allows it.";
	case budget_line::overseas:
		return "Buys goods for your provinces on other continents. Above 50% their POPs become less militant every month, below 50% more militant. Without such provinces nothing is spent.";
	default:
		return "";
	}
}

// name of a line; some of the texts already end with a colon, and those of the original game can have colours
inline std::string budget_line_title(sys::state& state, budget_line line) {
	auto const source = text::produce_simple_string(state, budget_line_name(line));
	std::string result;
	for(size_t i = 0; i < source.size(); ++i) {
		if(source[i] == '\xC2' && i + 1 < source.size() && source[i + 1] == '\xA7')
			i += 2;
		else
			result += source[i];
	}
	while(!result.empty() && (result.back() == ':' || result.back() == ' '))
		result.pop_back();
	return result;
}
inline std::string budget_line_label(sys::state& state, budget_line line) {
	return budget_line_title(state, line) + ":";
}

inline void describe_budget_line(sys::state& state, text::columnar_layout& contents, budget_line line) {
	auto box = text::open_layout_box(contents, 0);
	text::add_unparsed_text_to_layout_box(state, contents, box, budget_line_description(line));
	text::close_layout_box(contents, box);

	if(line == budget_line::military) {
		// the conditions of the POPs take this setting for the full pay
		auto const full_effect = int32_t(100.0f / std::max(state.defines.alice_military_spending_trigger_div, 1.0f));
		auto more = text::open_layout_box(contents, 0);
		text::add_unparsed_text_to_layout_box(state, contents, more, (full_effect < 100 ? "This effect is complete at " + std::to_string(full_effect) + "%: above it they only earn more. " : std::string()) + "At 50% they get a quarter of the full pay.");
		text::close_layout_box(contents, more);
	}
}

// the setting that the slider of a line changes
inline int8_t& budget_setting(command::budget_settings_data& settings, budget_line line) {
	switch(line) {
	case budget_line::poor_tax:
		return settings.poor_tax;
	case budget_line::middle_tax:
		return settings.middle_tax;
	case budget_line::rich_tax:
		return settings.rich_tax;
	case budget_line::tariffs_import:
		return settings.tariffs_import;
	case budget_line::tariffs_export:
		return settings.tariffs_export;
	case budget_line::army:
		return settings.land_spending;
	case budget_line::navy:
		return settings.naval_spending;
	case budget_line::construction:
		return settings.construction_spending;
	case budget_line::education:
		return settings.education_spending;
	case budget_line::administration:
		return settings.administrative_spending;
	case budget_line::social:
		return settings.social_spending;
	case budget_line::military:
		return settings.military_spending;
	case budget_line::domestic_investment:
		return settings.domestic_investment;
	default:
		return settings.overseas;
	}
}

inline command::budget_settings_data current_budget_settings(sys::state& state, dcon::nation_id n) {
	auto settings = command::make_empty_budget_settings();
	settings.poor_tax = int8_t(state.world.nation_get_poor_tax(n));
	settings.middle_tax = int8_t(state.world.nation_get_middle_tax(n));
	settings.rich_tax = int8_t(state.world.nation_get_rich_tax(n));
	settings.tariffs_import = int8_t(state.world.nation_get_tariffs_import(n));
	settings.tariffs_export = int8_t(state.world.nation_get_tariffs_export(n));
	settings.land_spending = int8_t(state.world.nation_get_land_spending(n));
	settings.naval_spending = int8_t(state.world.nation_get_naval_spending(n));
	settings.construction_spending = int8_t(state.world.nation_get_construction_spending(n));
	settings.education_spending = int8_t(state.world.nation_get_education_spending(n));
	settings.administrative_spending = int8_t(state.world.nation_get_administrative_spending(n));
	settings.social_spending = int8_t(state.world.nation_get_social_spending(n));
	settings.military_spending = int8_t(state.world.nation_get_military_spending(n));
	settings.domestic_investment = int8_t(state.world.nation_get_domestic_investment_spending(n));
	settings.overseas = int8_t(state.world.nation_get_overseas_spending(n));
	return settings;
}

// how many of its needs a pop covers: none, some of the basic ones, the basic ones, the everyday ones or the luxury ones
inline constexpr size_t welfare_group_count = 5;
using welfare_sizes = std::array<float, welfare_group_count>;

inline size_t pop_welfare_group(sys::state& state, dcon::pop_id pop) {
	if(pop_demographics::get_luxury_needs(state, pop) > 0.95f)
		return 4;
	if(pop_demographics::get_everyday_needs(state, pop) > 0.95f)
		return 3;
	auto const life_needs = pop_demographics::get_life_needs(state, pop);
	return life_needs > 0.95f ? 2 : (life_needs > 0.01f ? 1 : 0);
}

// the slices of the charts and the numbers of the tooltips use the same colors
inline text::text_color welfare_group_color(size_t group) {
	switch(group) {
	case 0:
		return text::text_color::red;
	case 1:
		return text::text_color::orange;
	case 2:
		return text::text_color::yellow;
	case 3:
		return text::text_color::green;
	default:
		return text::text_color::light_blue;
	}
}

inline void describe_welfare(sys::state& state, text::columnar_layout& contents, welfare_sizes const& sizes) {
	static constexpr std::array<std::string_view, welfare_group_count> names = { "no_need", "some_life_needs", "life_needs", "everyday_needs", "luxury_needs" };
	float total = 0.0f;
	for(auto const size : sizes)
		total += size;
	if(total <= 0.0f)
		return;
	for(size_t i = welfare_group_count; i-- > 0;) {
		auto box = text::open_layout_box(contents, 0);
		text::add_to_layout_box(state, contents, box, text::format_percentage(sizes[i] / total, 1), welfare_group_color(i));
		text::add_space_to_layout_box(state, contents, box);
		text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, names[i]));
		text::close_layout_box(contents, box);
	}
}

// What every line of the budget is worth. The window calculates it once per update and all of its texts and charts read it from
// here; a slider that is being dragged changes its own line, so that the totals follow the mouse.
struct budget_projection {
	std::array<float, budget_line_count> full{}; // with the slider at 100%, or the present amount if the line has no slider
	std::array<float, budget_line_count> current{};
	std::array<welfare_sizes, 3> welfare{}; // by strata
	float treasury = 0.0f;

	float amount_at(sys::state& state, dcon::nation_id n, budget_line line, int32_t setting) const {
		auto const share = float(setting) / 100.0f;
		switch(line) {
		case budget_line::military: // wages grow with the square of the setting
			return full[size_t(line)] * share * share;
		case budget_line::construction: // limited by the needs of each project
			return economy::estimate_construction_spending_from_budget(state, n, treasury * share);
		default:
			return full[size_t(line)] * share;
		}
	}
	void move_slider(sys::state& state, dcon::nation_id n, budget_line line, int32_t setting) {
		current[size_t(line)] = amount_at(state, n, line, setting);
	}

	void update(sys::state& state, dcon::nation_id n) {
		full.fill(0.0f);
		for(auto& w : welfare)
			w.fill(0.0f);
		auto const amount = [&](budget_line line) -> float& { return full[size_t(line)]; };
		treasury = std::max(0.0f, state.world.nation_get_stockpiles(n, economy::money));

		for(auto po : state.world.nation_get_province_ownership(n)) {
			auto const tax = economy::explain_tax_income_local(state, n, po.get_province());
			amount(budget_line::poor_tax) += tax.poor_potential * tax.local_multiplier;
			amount(budget_line::middle_tax) += tax.mid_potential * tax.local_multiplier;
			amount(budget_line::rich_tax) += tax.rich_potential * tax.local_multiplier;

			for(auto pl : po.get_province().get_pop_location()) {
				dcon::pop_id const pop = pl.get_pop().id;
				auto const strata = size_t(state.world.pop_type_get_strata(state.world.pop_get_poptype(pop)));
				if(strata < welfare.size())
					welfare[strata][pop_welfare_group(state, pop)] += state.world.pop_get_size(pop);
			}
		}

		// the estimates of the tariffs already include the present rates
		auto const import_rate = float(state.world.nation_get_tariffs_import(n));
		auto const export_rate = float(state.world.nation_get_tariffs_export(n));
		if(import_rate > 0.0f)
			amount(budget_line::tariffs_import) = economy::estimate_tariff_import_income(state, n) * 100.0f / import_rate;
		if(export_rate > 0.0f)
			amount(budget_line::tariffs_export) = economy::estimate_tariff_export_income(state, n) * 100.0f / export_rate;

		// these settings are a part of the treasury
		auto const pensions = std::max(0.0f, state.world.nation_get_modifier_values(n, sys::national_mod_offsets::pension_level));
		auto const benefits = std::max(0.0f, state.world.nation_get_modifier_values(n, sys::national_mod_offsets::unemployment_benefit));
		auto const investors = state.world.nation_get_demographics(n, demographics::to_key(state, state.culture_definitions.capitalists))
			+ state.world.nation_get_demographics(n, demographics::to_key(state, state.culture_definitions.aristocrat));
		amount(budget_line::education) = treasury;
		amount(budget_line::administration) = economy::estimate_spendings_administration(state, n, 1.0f);
		amount(budget_line::social) = pensions + benefits > 0.0f ? treasury : 0.0f;
		amount(budget_line::domestic_investment) = investors > 0.0f ? treasury : 0.0f;

		amount(budget_line::army) = economy::estimate_land_spending(state, n);
		amount(budget_line::navy) = economy::estimate_naval_spending(state, n);
		amount(budget_line::military) = economy::estimate_pop_payouts_by_income_type(state, n, culture::income_type::military);
		amount(budget_line::overseas) = economy::estimate_overseas_penalty_spending(state, n);

		amount(budget_line::stockpile_filling) = economy::estimate_stockpile_filling_spending(state, n);
		amount(budget_line::subsidies) = economy::estimate_subsidy_spending(state, n);
		amount(budget_line::interest) = economy::interest_payment(state, n);
		amount(budget_line::gold) = economy::estimate_gold_income(state, n);
		amount(budget_line::diplomatic_balance) = economy::estimate_diplomatic_balance(state, n);

		current = full;
		auto settings = current_budget_settings(state, n);
		for(size_t i = 0; i < budget_slider_count; ++i)
			move_slider(state, n, budget_line(i), int32_t(budget_setting(settings, budget_line(i))));
	}
};

struct budget_slider_signal {
	budget_line line = budget_line::poor_tax;
	int32_t setting = 0;
};

// goods bought for the armed forces, with their cost at the present position of the slider
template<typename F>
void describe_upkeep_goods(sys::state& state, text::columnar_layout& contents, dcon::nation_id n, float share, F const& demand) {
	for(uint32_t i = 1; i < state.world.commodity_size(); ++i) {
		dcon::commodity_id const cid{ dcon::commodity_id::value_base_t(i) };
		float amount = 0.0f;
		float value = 0.0f;
		float cost = 0.0f;
		state.world.nation_for_each_state_ownership(n, [&](dcon::state_ownership_id soid) {
			auto const market = state.world.state_instance_get_market_from_local_market(state.world.state_ownership_get_state(soid));
			auto const local_demand = demand(market, cid);
			auto const local_value = local_demand * economy::price(state, market, cid);
			amount += local_demand;
			value += local_value;
			cost += local_value * state.world.market_get_demand_satisfaction(market, cid);
		});
		if(amount <= 0.0f)
			continue;
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::name, state.world.commodity_get_name(cid));
		text::add_to_substitution_map(m, text::variable_type::val, text::fp_currency{ value / amount });
		text::add_to_substitution_map(m, text::variable_type::need, text::fp_four_places{ amount });
		text::add_to_substitution_map(m, text::variable_type::cost, text::fp_currency{ cost * share });
		auto box = text::open_layout_box(contents, 0);
		text::add_unparsed_text_to_layout_box(state, contents, box, text::get_commodity_text_icon(state, cid));
		text::localised_format_box(state, contents, box, "alice_spending_commodity", m);
		text::close_layout_box(contents, box);
	}
}

// public works under way, the most expensive ones first
inline void describe_construction_projects(sys::state& state, text::columnar_layout& contents, dcon::nation_id n) {
	constexpr size_t max_lines = 30;
	std::vector<std::pair<std::string, float>> projects;
	auto const add_project = [&](std::string const& what, dcon::province_id where, float spending) {
		projects.emplace_back(what + " (" + text::produce_simple_string(state, state.world.province_get_name(where)) + ")", spending);
	};

	auto const explanation = economy::explain_construction_spending_now(state, n);
	for(auto const& data : explanation.factories) {
		auto const type = state.world.factory_construction_get_type(data.construction);
		add_project(text::produce_simple_string(state, state.world.factory_type_get_name(type)),
			state.world.factory_construction_get_province(data.construction), data.spending);
	}
	for(auto const& data : explanation.province_buildings) {
		auto const type = economy::province_building_type(state.world.province_building_construction_get_type(data.construction));
		add_project(text::produce_simple_string(state, economy::province_building_type_get_name(type)),
			state.world.province_building_construction_get_province(data.construction), data.spending);
	}
	for(auto const& data : explanation.land_units) {
		auto const type = state.world.province_land_construction_get_type(data.construction);
		add_project(text::produce_simple_string(state, state.military_definitions.unit_base_definitions[type].name),
			state.world.pop_get_province_from_pop_location(state.world.province_land_construction_get_pop(data.construction)), data.spending);
	}
	for(auto const& data : explanation.naval_units) {
		auto const type = state.world.province_naval_construction_get_type(data.construction);
		add_project(text::produce_simple_string(state, state.military_definitions.unit_base_definitions[type].name),
			state.world.province_naval_construction_get_province(data.construction), data.spending);
	}

	std::stable_sort(projects.begin(), projects.end(), [](auto const& a, auto const& b) { return a.second > b.second; });
	for(size_t i = 0; i < projects.size() && i < max_lines; ++i) {
		auto box = text::open_layout_box(contents, 0);
		text::add_to_layout_box(state, contents, box, text::format_money(projects[i].second), text::text_color::red);
		text::add_space_to_layout_box(state, contents, box);
		text::add_to_layout_box(state, contents, box, projects[i].first);
		text::close_layout_box(contents, box);
	}
	if(projects.size() > max_lines) {
		auto box = text::open_layout_box(contents, 0);
		text::add_to_layout_box(state, contents, box, "+ " + std::to_string(projects.size() - max_lines));
		text::close_layout_box(contents, box);
	}
}

template<budget_line Line>
class budget_slider : public scrollbar {
public:
	budget_projection* projection = nullptr;

	// makes the slider shorter than the one of the .gui file
	void set_track_width(int16_t width) noexcept {
		if(!track || !right)
			return;
		track->base_data.size.x = width;
		settings.track_size = width;
		right->base_data.position.x = int16_t(width + settings.buttons_size);
		base_data.size.x = int16_t(width + settings.buttons_size * 2);
	}

	void on_value_change(sys::state& state, int32_t v) noexcept override {
		announce(state, v);
	}
	// also called after a click on one of the arrows
	void on_drag_finish(sys::state& state) noexcept override {
		if(stored_value == sent_value)
			return;
		sent_value = stored_value;
		auto new_settings = command::make_empty_budget_settings();
		budget_setting(new_settings, Line) = int8_t(stored_value);
		command::change_budget_settings(state, state.local_player_nation, new_settings);
	}

	void on_update(sys::state& state) noexcept override {
		auto const n = state.local_player_nation;
		auto lowest = economy::budget_minimums(state, n);
		auto highest = economy::budget_maximums(state, n);

		mutable_scrollbar_settings limits;
		limits.lower_value = 0;
		limits.upper_value = 100;
		limits.using_limits = true;
		limits.lower_limit = int32_t(budget_setting(lowest, Line));
		limits.upper_limit = int32_t(budget_setting(highest, Line));
		change_settings(state, limits);

		if(state.ui_state.drag_target != slider) {
			auto present = current_budget_settings(state, n);
			update_raw_value(state, int32_t(budget_setting(present, Line)));
			sent_value = stored_value;
		}
		announce(state, stored_value);
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto const n = state.local_player_nation;
		{
			auto box = text::open_layout_box(contents, 0);
			text::add_to_layout_box(state, contents, box, budget_line_label(state, Line), text::text_color::yellow);
			text::add_space_to_layout_box(state, contents, box);
			text::localised_single_sub_box(state, contents, box, "alice_budget_setting_percent", text::variable_type::perc, text::int_percentage{ stored_value });
			text::close_layout_box(contents, box);
		}
		describe_budget_line(state, contents, Line);
		text::add_line_break_to_layout(state, contents);

		if constexpr(Line == budget_line::poor_tax || Line == budget_line::middle_tax || Line == budget_line::rich_tax) {
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::tax_efficiency, true);
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::min_tax, true);
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::max_tax, true);
		} else if constexpr(Line == budget_line::tariffs_import || Line == budget_line::tariffs_export) {
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::tariff_efficiency_modifier, true);
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::min_tariff, true);
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::max_tariff, true);
		} else if constexpr(Line == budget_line::social) {
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::min_social_spending, true);
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::max_social_spending, true);
		} else if constexpr(Line == budget_line::military) {
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::min_military_spending, true);
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::max_military_spending, true);
		} else if constexpr(Line == budget_line::domestic_investment) {
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::min_domestic_investment, true);
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::max_domestic_investment, true);
		} else if constexpr(Line == budget_line::army) {
			active_modifiers_description(state, contents, n, 0, sys::national_mod_offsets::min_land_upkeep, true);
			describe_upkeep_goods(state, contents, n, float(stored_value) / 100.0f,
				[&](dcon::market_id m, dcon::commodity_id c) { return state.world.market_get_army_demand(m, c); });
		} else if constexpr(Line == budget_line::navy) {
			describe_upkeep_goods(state, contents, n, float(stored_value) / 100.0f,
				[&](dcon::market_id m, dcon::commodity_id c) { return state.world.market_get_navy_demand(m, c); });
		} else if constexpr(Line == budget_line::construction) {
			describe_construction_projects(state, contents, n);
		}
	}

private:
	int32_t sent_value = -1;

	// tells the window where the slider is, for the amounts and percentages
	void announce(sys::state& state, int32_t v) noexcept {
		if(projection)
			projection->move_slider(state, state.local_player_nation, Line, v);
		send(state, parent, budget_slider_signal{ Line, v });
	}
};

// the name or the icon of a line, that explains what its slider does
template<class element_type>
class budget_explained : public element_type {
public:
	budget_line line = budget_line::poor_tax;

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto box = text::open_layout_box(contents, 0);
		text::add_to_layout_box(state, contents, box, budget_line_title(state, line), text::text_color::yellow);
		text::close_layout_box(contents, box);
		describe_budget_line(state, contents, line);
	}
};

// position of one slider, in percent
class budget_setting_text : public simple_text_element_base {
public:
	budget_line line = budget_line::poor_tax;

	message_result set(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<budget_slider_signal>()) {
			auto const signal = any_cast<budget_slider_signal>(payload);
			if(signal.line == line)
				set_text(state, std::to_string(signal.setting) + "%");
			return message_result::consumed;
		}
		return message_result::unseen;
	}
};

enum class budget_amount_style : uint8_t { income, expense, balance };

// sum of some lines of the budget
class budget_amount_text : public color_text_element {
public:
	budget_projection const* projection = nullptr;
	uint32_t lines = 0;
	budget_amount_style style = budget_amount_style::income;
	bool colored = true;

	float line_amount(budget_line line) const {
		auto const value = projection->current[size_t(line)];
		return style == budget_amount_style::balance && budget_line_is_expense(line) ? -value : value;
	}

	void refresh(sys::state& state) {
		if(!projection)
			return;
		float total = 0.0f;
		for(size_t i = 0; i < budget_line_count; ++i) {
			if((lines & budget_line_bit(budget_line(i))) != 0)
				total += line_amount(budget_line(i));
		}
		auto const gain = style == budget_amount_style::expense ? -total : total;
		if(!colored || std::abs(gain) < 0.005f)
			color = text::text_color::black;
		else
			color = gain > 0.0f ? text::text_color::dark_green : text::text_color::dark_red;
		set_text(state, text::format_money(total));
	}

	void on_update(sys::state& state) noexcept override {
		refresh(state);
	}
	message_result set(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<budget_slider_signal>()) {
			if((lines & budget_line_bit(any_cast<budget_slider_signal>(payload).line)) != 0)
				refresh(state);
			return message_result::consumed;
		}
		return message_result::unseen;
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		if(!projection)
			return;
		for(size_t i = 0; i < budget_line_count; ++i) {
			auto const line = budget_line(i);
			if((lines & budget_line_bit(line)) == 0)
				continue;
			auto const amount = line_amount(line);
			if(std::abs(amount) < 0.005f && lines != budget_line_bit(line))
				continue;
			auto const gain = style == budget_amount_style::expense ? -amount : amount;
			auto box = text::open_layout_box(contents, 0);
			text::add_to_layout_box(state, contents, box, budget_line_label(state, line));
			text::add_space_to_layout_box(state, contents, box);
			text::add_to_layout_box(state, contents, box, text::format_money(amount),
				gain < 0.0f ? text::text_color::red : text::text_color::green);
			text::close_layout_box(contents, box);
		}
	}
};

class budget_diplomatic_balance_text : public budget_amount_text {
public:
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto const n = state.local_player_nation;
		auto const add_amount = [&](std::string_view income_key, std::string_view expense_key, float amount) {
			if(amount != 0.0f)
				text::add_line(state, contents, amount > 0.0f ? income_key : expense_key, text::variable_type::val, text::fp_one_place{ amount });
		};
		add_amount("warsubsidies_income", "warsubsidies_expense",
			economy::estimate_war_subsidies_income(state, n) - economy::estimate_war_subsidies_spending(state, n));
		add_amount("warindemnities_income", "warindemnities_expense",
			economy::estimate_reparations_income(state, n) - economy::estimate_reparations_spending(state, n));

		auto const received = economy::estimate_subject_payments_received(state, n);
		if(received != 0.0f) {
			text::add_line(state, contents, "subjectpayments_income", text::variable_type::val, text::fp_one_place{ received });
			for(auto rel : state.world.nation_get_overlord_as_ruler(n)) {
				auto const subject = rel.get_subject().id;
				text::add_line(state, contents, "subjectpayments_income_row", text::variable_type::val,
					text::fp_one_place{ economy::estimate_subject_payments_paid(state, subject) }, text::variable_type::country, subject, 15);
			}
		}
		auto const paid = economy::estimate_subject_payments_paid(state, n);
		if(paid != 0.0f)
			text::add_line(state, contents, "subjectpayments_expense", text::variable_type::val, text::fp_one_place{ paid });
	}
};

class budget_administrative_efficiency_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		set_text(state, text::format_percentage(state.world.nation_get_administrative_efficiency(state.local_player_nation)));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto const n = state.local_player_nation;

		text::add_line(state, contents, "admin_explain_1", text::variable_type::val,
			text::fp_percentage{ 1.0f + state.world.nation_get_modifier_values(n, sys::national_mod_offsets::administrative_efficiency_modifier) });
		active_modifiers_description(state, contents, n, 15, sys::national_mod_offsets::administrative_efficiency_modifier, false);

		auto const non_colonial = state.world.nation_get_non_colonial_population(n);
		auto const bureaucrats = non_colonial > 0.0f ? state.world.nation_get_non_colonial_bureaucrats(n) / non_colonial : 0.0f;
		text::add_line(state, contents, "admin_explain_2", text::variable_type::val, text::fp_percentage{ bureaucrats });

		float issue_sum = 0.0f;
		for(auto i : state.culture_definitions.social_issues)
			issue_sum += state.world.issue_option_get_administrative_multiplier(state.world.nation_get_issues(n, i));
		auto const from_issues = issue_sum * state.defines.bureaucracy_percentage_increment;
		text::add_line(state, contents, "admin_explain_3",
			text::variable_type::val, text::fp_percentage{ from_issues + state.defines.max_bureaucracy_percentage },
			text::variable_type::x, text::fp_percentage{ state.defines.max_bureaucracy_percentage },
			text::variable_type::y, text::fp_percentage{ from_issues });
	}
};

// how well the needs of the pops of a strata are covered
class budget_welfare_piechart : public element_base {
	static constexpr int32_t resolution = 200;
	static constexpr int32_t channels = 3;

	ogl::data_texture data_texture{ resolution, channels };
	float radius = 0.0f;
	bool has_pops = false;

public:
	budget_projection const* projection = nullptr;
	culture::pop_strata strata = culture::pop_strata::poor;

	void on_create(sys::state& state) noexcept override {
		// as in the other charts, the size in the .gfx file is the radius
		base_data.position.x = int16_t(base_data.position.x - base_data.size.x);
		radius = float(base_data.size.x);
		base_data.size.x = int16_t(base_data.size.x * 2);
		base_data.size.y = int16_t(base_data.size.y * 2);
	}
	void on_update(sys::state& state) noexcept override {
		has_pops = false;
		if(!projection)
			return;
		auto const& sizes = projection->welfare[size_t(strata)];
		float total = 0.0f;
		for(auto const size : sizes)
			total += size;
		if(total <= 0.0f)
			return;

		size_t group = 0;
		float passed = sizes[0];
		for(int32_t i = 0; i < resolution; ++i) {
			while(group + 1 < welfare_group_count && passed < (float(i) + 0.5f) * total / float(resolution)) {
				++group;
				passed += sizes[group];
			}
			auto const color = get_text_color(state, welfare_group_color(group));
			data_texture.data[i * channels] = uint8_t(color.r * 255.0f);
			data_texture.data[i * channels + 1] = uint8_t(color.g * 255.0f);
			data_texture.data[i * channels + 2] = uint8_t(color.b * 255.0f);
		}
		data_texture.data_updated = true;
		has_pops = true;
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(has_pops)
			ogl::render_piechart(state, ogl::color_modification::none, float(x), float(y), float(base_data.size.x), data_texture);
	}

	message_result test_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		auto const dx = float(x) - radius;
		auto const dy = float(y) - radius;
		return type != mouse_probe_type::scroll && dx * dx + dy * dy <= radius * radius ? message_result::consumed : message_result::unseen;
	}
	message_result on_lbutton_down(sys::state& state, int32_t x, int32_t y, sys::key_modifiers mods) noexcept override {
		return message_result::consumed;
	}
	message_result on_rbutton_down(sys::state& state, int32_t x, int32_t y, sys::key_modifiers mods) noexcept override {
		return message_result::consumed;
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		if(projection)
			describe_welfare(state, contents, projection->welfare[size_t(strata)]);
	}
};

class budget_pop_type_icon : public opaque_element_base {
public:
	dcon::pop_type_id type{};

	void set_type(sys::state& state, dcon::pop_type_id t) {
		type = t;
		frame = int32_t(state.world.pop_type_get_sprite(t) - 1);
	}
	void on_update(sys::state& state) noexcept override {
		disabled = state.world.nation_get_demographics(state.local_player_nation, demographics::to_key(state, type)) < 1.0f;
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto const n = state.local_player_nation;
		text::add_line(state, contents, state.world.pop_type_get_name(type));

		welfare_sizes sizes{};
		float total = 0.0f;
		for(auto po : state.world.nation_get_province_ownership(n)) {
			for(auto pl : po.get_province().get_pop_location()) {
				dcon::pop_id const pop = pl.get_pop().id;
				if(state.world.pop_get_poptype(pop) == type) {
					auto const size = state.world.pop_get_size(pop);
					sizes[pop_welfare_group(state, pop)] += size;
					total += size;
				}
			}
		}
		if(total <= 0.0f) {
			text::add_line(state, contents, "no_pops_of_type");
			return;
		}

		auto const strata = culture::pop_strata(state.world.pop_type_get_strata(type));
		auto const strata_total = state.world.nation_get_demographics(n, strata == culture::pop_strata::poor ? demographics::poor_total
			: strata == culture::pop_strata::middle ? demographics::middle_total : demographics::rich_total);
		if(strata_total > 0.0f)
			text::add_line(state, contents, "percent_of_pop_strata", text::variable_type::val, text::fp_percentage{ total / strata_total });
		text::add_line_break_to_layout(state, contents);
		describe_welfare(state, contents, sizes);
	}
};

class budget_pop_type_item : public window_element_base {
	budget_pop_type_icon* icon = nullptr;

public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "pop") {
			auto ptr = make_element_by_type<budget_pop_type_icon>(state, id);
			icon = ptr.get();
			return ptr;
		}
		return nullptr;
	}
	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<wrapped_listbox_row_content<dcon::pop_type_id>>()) {
			if(icon)
				icon->set_type(state, any_cast<wrapped_listbox_row_content<dcon::pop_type_id>>(payload).content);
			return message_result::consumed;
		}
		return message_result::unseen;
	}
};

// pops that pay a tax
template<culture::pop_strata Strata>
class budget_taxed_pops_list : public overlapping_listbox_element_base<budget_pop_type_item, dcon::pop_type_id> {
protected:
	std::string_view get_row_element_name() override {
		return "pop_listitem";
	}

public:
	void on_create(sys::state& state) noexcept override {
		overlapping_listbox_element_base<budget_pop_type_item, dcon::pop_type_id>::on_create(state);
		state.world.for_each_pop_type([&](dcon::pop_type_id pt) {
			if(state.world.pop_type_get_strata(pt) == uint8_t(Strata))
				row_contents.push_back(pt);
		});
		update(state);
	}
};

// pops that live on an expense
template<culture::income_type Income>
class budget_paid_pops_list : public overlapping_listbox_element_base<budget_pop_type_item, dcon::pop_type_id> {
protected:
	std::string_view get_row_element_name() override {
		return Income == culture::income_type::military ? "pop_listitem" : "pop_listitem_small";
	}

public:
	void on_create(sys::state& state) noexcept override {
		overlapping_listbox_element_base<budget_pop_type_item, dcon::pop_type_id>::on_create(state);
		state.world.for_each_pop_type([&](dcon::pop_type_id pt) {
			if(state.world.pop_type_get_life_needs_income_type(pt) == uint8_t(Income)
				|| state.world.pop_type_get_everyday_needs_income_type(pt) == uint8_t(Income)
				|| state.world.pop_type_get_luxury_needs_income_type(pt) == uint8_t(Income))
				row_contents.push_back(pt);
		});
		update(state);
	}
};

class budget_debt_piechart : public piechart<dcon::nation_id> {
public:
	void on_update(sys::state& state) noexcept override {
		distribution.clear();
		if(state.world.nation_get_local_loan(state.local_player_nation) > 0.0f)
			distribution.emplace_back(state.local_player_nation, 1.0f);
		update_chart(state);
	}
};

struct budget_loan {
	dcon::nation_id lender;
	float amount = 0.0f;

	bool operator==(budget_loan const& o) const noexcept {
		return lender == o.lender && amount == o.amount;
	}
	bool operator!=(budget_loan const& o) const noexcept {
		return !(*this == o);
	}
};

class budget_loan_lender_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		set_text(state, text::produce_simple_string(state, text::get_name(state, retrieve<budget_loan>(state, parent).lender)));
	}
};

class budget_loan_amount_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		set_text(state, text::format_money(retrieve<budget_loan>(state, parent).amount));
	}
};

class budget_loan_row : public listbox_row_element_base<budget_loan> {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "who")
			return make_element_by_type<budget_loan_lender_text>(state, id);
		if(name == "debt")
			return make_element_by_type<budget_loan_amount_text>(state, id);
		return nullptr;
	}
};

class budget_loans_listbox : public listbox_element_base<budget_loan_row, budget_loan> {
protected:
	std::string_view get_row_element_name() override {
		return "debt_listitem";
	}

public:
	void on_update(sys::state& state) noexcept override {
		row_contents.clear();
		auto const loan = state.world.nation_get_local_loan(state.local_player_nation);
		if(loan > 0.0f)
			row_contents.push_back(budget_loan{ state.local_player_nation, loan });
		update(state);
	}
};

class budget_debt_checkbox : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto const n = state.local_player_nation;
		auto const bankrupt_until = state.world.nation_get_bankrupt_until(n);
		frame = state.world.nation_get_is_debt_spending(n) ? 1 : 0;
		disabled = (bankrupt_until && state.current_date < bankrupt_until) || economy::max_loan(state, n) <= 0.0f;
	}
	void button_action(sys::state& state) noexcept override {
		command::enable_debt(state, state.local_player_nation, !state.world.nation_get_is_debt_spending(state.local_player_nation));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto const n = state.local_player_nation;
		auto const bankrupt_until = state.world.nation_get_bankrupt_until(n);
		if(bankrupt_until && state.current_date < bankrupt_until) {
			text::add_line(state, contents, "alice_currently_bankrupt", text::variable_type::x, bankrupt_until);
		} else if(economy::max_loan(state, n) <= 0.0f) {
			text::add_line(state, contents, "alice_no_loans_possible");
		} else {
			text::add_line(state, contents, "alice_debt_spending");
			text::add_line_break_to_layout(state, contents);
			text::add_line(state, contents, "alice_loan_size", text::variable_type::x, text::fp_currency{ economy::max_loan(state, n) });
			text::add_line(state, contents, "alice_loan_size_mod", text::variable_type::x,
				text::fp_percentage_one_place{ state.world.nation_get_modifier_values(n, sys::national_mod_offsets::max_loan_modifier) });
		}
	}
};

class budget_window : public window_element_base {
	budget_projection projection;
	// elements of the .gui file that are used as models for the additional ones
	dcon::gui_def_id percentage_definition;
	dcon::gui_def_id header_definition;
	dcon::gui_def_id tariff_slider_definition;

	template<typename T>
	static void place(T& element, int16_t x, int16_t y) {
		element.base_data.position.x = x;
		element.base_data.position.y = y;
	}

	template<budget_line Line>
	std::unique_ptr<budget_slider<Line>> make_slider(sys::state& state, dcon::gui_def_id id) {
		auto ptr = make_element_by_type<budget_slider<Line>>(state, id);
		ptr->projection = &projection;
		return ptr;
	}
	std::unique_ptr<budget_amount_text> make_amount(sys::state& state, dcon::gui_def_id id, budget_amount_style style, uint32_t lines) {
		auto ptr = make_element_by_type<budget_amount_text>(state, id);
		ptr->projection = &projection;
		ptr->style = style;
		ptr->lines = lines;
		return ptr;
	}
	// the boxes of the .gui file are too narrow for the large amounts of the late game
	std::unique_ptr<budget_amount_text> make_wide_amount(sys::state& state, dcon::gui_def_id id, budget_amount_style style, uint32_t lines) {
		constexpr int16_t extra = 10;
		auto ptr = make_amount(state, id, style, lines);
		ptr->base_data.position.x = int16_t(ptr->base_data.position.x - extra);
		ptr->base_data.size.x = int16_t(ptr->base_data.size.x + extra * 2);
		return ptr;
	}
	std::unique_ptr<budget_welfare_piechart> make_welfare_chart(sys::state& state, dcon::gui_def_id id, culture::pop_strata strata) {
		auto ptr = make_element_by_type<budget_welfare_piechart>(state, id);
		ptr->projection = &projection;
		ptr->strata = strata;
		return ptr;
	}

	template<class element_type>
	static std::unique_ptr<budget_explained<element_type>> make_explained(sys::state& state, dcon::gui_def_id id, budget_line line) {
		auto ptr = make_element_by_type<budget_explained<element_type>>(state, id);
		ptr->line = line;
		return ptr;
	}

	void add_percentage(sys::state& state, budget_line line, int16_t x, int16_t y, int16_t width) {
		if(!percentage_definition)
			return;
		auto ptr = make_element_by_type<budget_setting_text>(state, percentage_definition);
		ptr->line = line;
		place(*ptr, x, y);
		ptr->base_data.size.x = width;
		add_child_to_front(std::move(ptr));
	}
	void add_tariff_header(sys::state& state, budget_line line, int16_t x, int16_t y, int16_t width) {
		if(!header_definition)
			return;
		auto ptr = make_explained<simple_text_element_base>(state, header_definition, line);
		place(*ptr, x, y);
		ptr->base_data.size.x = width;
		ptr->base_data.data.text.txt = state.lookup_key(budget_line_name(line));
		ptr->on_reset_text(state);
		add_child_to_front(std::move(ptr));
	}

	// expenses that did not exist in the original game
	template<budget_line Line>
	void add_expense_row(sys::state& state, std::string_view label_name, std::string_view slider_name, std::string_view value_name, int16_t y) {
		auto label = make_element_by_type<budget_explained<simple_text_element_base>>(state, label_name);
		auto slider = make_element_by_type<budget_slider<Line>>(state, slider_name);
		auto value = make_element_by_type<budget_amount_text>(state, value_name);
		if(!label || !slider || !value)
			return;
		label->line = Line;
		place(*label, 38, y);
		add_child_to_front(std::move(label));

		slider->projection = &projection;
		slider->set_track_width(150);
		place(*slider, 228, y);
		add_child_to_front(std::move(slider));

		add_percentage(state, Line, 184, y, 40);

		value->projection = &projection;
		value->style = budget_amount_style::expense;
		value->lines = budget_line_bit(Line);
		place(*value, 412, y);
		value->base_data.size.x = 66;
		add_child_to_front(std::move(value));
	}

public:
	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);

		add_percentage(state, budget_line::poor_tax, 341, 104, 70);
		add_percentage(state, budget_line::middle_tax, 341, 186, 70);
		add_percentage(state, budget_line::rich_tax, 341, 268, 70);

		add_percentage(state, budget_line::army, 868, 97, 37);
		add_percentage(state, budget_line::navy, 868, 116, 37);
		add_percentage(state, budget_line::construction, 868, 135, 37);
		add_percentage(state, budget_line::education, 868, 184, 37);
		add_percentage(state, budget_line::administration, 868, 240, 37);
		add_percentage(state, budget_line::social, 868, 290, 37);
		add_percentage(state, budget_line::military, 868, 372, 37);

		add_tariff_header(state, budget_line::tariffs_import, 555, 480, 170);
		add_percentage(state, budget_line::tariffs_import, 688, 499, 37);
		add_tariff_header(state, budget_line::tariffs_export, 729, 480, 170);
		add_percentage(state, budget_line::tariffs_export, 862, 499, 37);
		if(tariff_slider_definition) {
			auto ptr = make_slider<budget_line::tariffs_export>(state, tariff_slider_definition);
			ptr->set_track_width(100);
			place(*ptr, 729, 498);
			add_child_to_front(std::move(ptr));
		}

		{
			auto ptr = make_element_by_type<budget_debt_checkbox>(state, "alice_debt_checkbox");
			if(ptr)
				add_child_to_front(std::move(ptr));
		}
		add_expense_row<budget_line::domestic_investment>(state, "alice_domestic_investment_label", "alice_domestic_investment_slider", "alice_domestic_investment_value", 447);
		add_expense_row<budget_line::overseas>(state, "alice_overseas_maintenance_label", "alice_overseas_maintenance_slider", "alice_overseas_maintenance_value", 591);

		set_visible(state, false);
	}

	// runs before the updates of the elements in the window
	void on_update(sys::state& state) noexcept override {
		projection.update(state, state.local_player_nation);
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "main_bg") {
			return make_element_by_type<image_element_base>(state, id);
		} else if(name == "bg_budget") {
			return make_element_by_type<opaque_element_base>(state, id);
		} else if(name == "close_button") {
			return make_element_by_type<generic_close_button>(state, id);
		} else if(name == "chart_0") {
			return make_welfare_chart(state, id, culture::pop_strata::poor);
		} else if(name == "chart_1") {
			return make_welfare_chart(state, id, culture::pop_strata::middle);
		} else if(name == "chart_2") {
			return make_welfare_chart(state, id, culture::pop_strata::rich);
		} else if(name == "tax_0_desc") {
			return make_explained<simple_text_element_base>(state, id, budget_line::poor_tax);
		} else if(name == "tax_1_desc") {
			return make_explained<simple_text_element_base>(state, id, budget_line::middle_tax);
		} else if(name == "tax_2_desc") {
			return make_explained<simple_text_element_base>(state, id, budget_line::rich_tax);
		} else if(name == "nat_stock_land_icon") {
			return make_explained<image_element_base>(state, id, budget_line::army);
		} else if(name == "nat_stock_naval_icon") {
			return make_explained<image_element_base>(state, id, budget_line::navy);
		} else if(name == "nat_stock_construction_icon") {
			return make_explained<image_element_base>(state, id, budget_line::construction);
		} else if(name == "icon_0") {
			return make_explained<image_element_base>(state, id, budget_line::poor_tax);
		} else if(name == "icon_1") {
			return make_explained<image_element_base>(state, id, budget_line::middle_tax);
		} else if(name == "icon_2") {
			return make_explained<image_element_base>(state, id, budget_line::rich_tax);
		} else if(name == "icon_7") {
			return make_explained<image_element_base>(state, id, budget_line::education);
		} else if(name == "icon_8") {
			return make_explained<image_element_base>(state, id, budget_line::administration);
		} else if(name == "icon_9") {
			return make_explained<image_element_base>(state, id, budget_line::social);
		} else if(name == "icon_10") {
			return make_explained<image_element_base>(state, id, budget_line::military);
		} else if(name == "mil_cost_desc") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			ptr->base_data.position.x += 6; // it would touch the name of the line
			return ptr;
		} else if(name == "overseas_desc") {
			return make_explained<simple_text_element_base>(state, id, budget_line::overseas);
		} else if(name == "education_desc") {
			return make_explained<simple_text_element_base>(state, id, budget_line::education);
		} else if(name == "admin_desc") {
			return make_explained<simple_text_element_base>(state, id, budget_line::administration);
		} else if(name == "soc_stand_desc") {
			return make_explained<simple_text_element_base>(state, id, budget_line::social);
		} else if(name == "mil_spend_desc") {
			return make_explained<simple_text_element_base>(state, id, budget_line::military);
		} else if(name == "tax_0_slider") {
			return make_slider<budget_line::poor_tax>(state, id);
		} else if(name == "tax_1_slider") {
			return make_slider<budget_line::middle_tax>(state, id);
		} else if(name == "tax_2_slider") {
			return make_slider<budget_line::rich_tax>(state, id);
		} else if(name == "land_stockpile_slider") {
			return make_slider<budget_line::army>(state, id);
		} else if(name == "naval_stockpile_slider") {
			return make_slider<budget_line::navy>(state, id);
		} else if(name == "projects_stockpile_slider") {
			return make_slider<budget_line::construction>(state, id);
		} else if(name == "exp_0_slider") {
			return make_slider<budget_line::education>(state, id);
		} else if(name == "exp_1_slider") {
			return make_slider<budget_line::administration>(state, id);
		} else if(name == "exp_2_slider") {
			return make_slider<budget_line::social>(state, id);
		} else if(name == "exp_3_slider") {
			return make_slider<budget_line::military>(state, id);
		} else if(name == "tariff_slider") {
			tariff_slider_definition = id;
			auto ptr = make_slider<budget_line::tariffs_import>(state, id);
			ptr->set_track_width(100);
			place(*ptr, 555, 498);
			return ptr;
		} else if(name == "tax_0_inc") {
			return make_amount(state, id, budget_amount_style::income, budget_line_bit(budget_line::poor_tax));
		} else if(name == "tax_1_inc") {
			return make_amount(state, id, budget_amount_style::income, budget_line_bit(budget_line::middle_tax));
		} else if(name == "tax_2_inc") {
			return make_amount(state, id, budget_amount_style::income, budget_line_bit(budget_line::rich_tax));
		} else if(name == "gold_inc") {
			return make_wide_amount(state, id, budget_amount_style::income, budget_line_bit(budget_line::gold));
		} else if(name == "total_inc") {
			return make_amount(state, id, budget_amount_style::income, budget_income_lines);
		} else if(name == "ind_sub_val") {
			return make_wide_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::subsidies));
		} else if(name == "nat_stock_val") { // goods for the reserves
			return make_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::stockpile_filling));
		} else if(name == "nat_stock_est") {
			return make_amount(state, id, budget_amount_style::expense, budget_line_mask(budget_line::army, budget_line::navy, budget_line::construction));
		} else if(name == "mil_cost_val") {
			return make_amount(state, id, budget_amount_style::expense, budget_line_mask(budget_line::army, budget_line::navy));
		} else if(name == "overseas_cost_val") {
			return make_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::overseas));
		} else if(name == "exp_val_0") {
			return make_wide_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::education));
		} else if(name == "exp_val_1") {
			return make_wide_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::administration));
		} else if(name == "exp_val_2") {
			return make_wide_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::social));
		} else if(name == "exp_val_3") {
			return make_wide_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::military));
		} else if(name == "total_exp") {
			return make_amount(state, id, budget_amount_style::expense, budget_expense_lines);
		} else if(name == "tariff_val") {
			return make_amount(state, id, budget_amount_style::income, budget_line_mask(budget_line::tariffs_import, budget_line::tariffs_export));
		} else if(name == "diplomatic_balance") {
			auto ptr = make_element_by_type<budget_diplomatic_balance_text>(state, id);
			ptr->projection = &projection;
			ptr->style = budget_amount_style::balance;
			ptr->lines = budget_line_bit(budget_line::diplomatic_balance);
			return ptr;
		} else if(name == "balance") {
			return make_amount(state, id, budget_amount_style::balance, budget_all_lines);
		} else if(name == "admin_efficiency") {
			return make_element_by_type<budget_administrative_efficiency_text>(state, id);
		} else if(name == "total_funds_val") {
			return make_element_by_type<nation_budget_funds_text>(state, id);
		} else if(name == "national_bank_val") {
			return make_element_by_type<nation_budget_bank_text>(state, id);
		} else if(name == "debt_val") {
			return make_element_by_type<nation_budget_debt_text>(state, id);
		} else if(name == "interest_val") {
			return make_element_by_type<nation_budget_interest_text>(state, id);
		} else if(name == "chart_debt") {
			return make_element_by_type<budget_debt_piechart>(state, id);
		} else if(name == "debt_listbox") {
			return make_element_by_type<budget_loans_listbox>(state, id);
		} else if(name == "tax_0_pops") {
			return make_element_by_type<budget_taxed_pops_list<culture::pop_strata::poor>>(state, id);
		} else if(name == "tax_1_pops") {
			return make_element_by_type<budget_taxed_pops_list<culture::pop_strata::middle>>(state, id);
		} else if(name == "tax_2_pops") {
			return make_element_by_type<budget_taxed_pops_list<culture::pop_strata::rich>>(state, id);
		} else if(name == "exp_0_pops") {
			return make_element_by_type<budget_paid_pops_list<culture::income_type::education>>(state, id);
		} else if(name == "exp_1_pops") {
			return make_element_by_type<budget_paid_pops_list<culture::income_type::administration>>(state, id);
		} else if(name == "exp_3_pops") {
			return make_element_by_type<budget_paid_pops_list<culture::income_type::military>>(state, id);
		} else if(name == "tariffs_percent") {
			percentage_definition = id;
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "tariffs") {
			header_definition = id;
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "tariff_mid" || name == "tab_takenloans" || name == "tab_givenloans" || name == "takenloans_text"
			|| name == "givenloans_text" || name == "take_loan" || name == "repay_loan" || name == "gunboat_alert") {
			return make_element_by_type<invisible_element>(state, id);
		} else {
			return nullptr;
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::nation_id>()) {
			payload.emplace<dcon::nation_id>(state.local_player_nation);
			return message_result::consumed;
		} else if(payload.holds_type<budget_slider_signal>()) {
			impl_set(state, payload);
			return message_result::consumed;
		}
		return message_result::unseen;
	}
};

} // namespace ui
