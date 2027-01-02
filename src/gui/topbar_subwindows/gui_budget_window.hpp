#pragma once

#include <algorithm>
#include <array>
#include <cmath>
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
// Every amount is what is really collected or paid, by the rules of the budget of a player in economy.hpp.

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
	// lines without a slider
	overseas,
	stockpile_filling,
	interest,
	gold,
	diplomatic_balance,
	//
	count
};

inline constexpr size_t budget_line_count = size_t(budget_line::count);
inline constexpr size_t budget_slider_count = size_t(budget_line::domestic_investment) + 1;

constexpr uint32_t budget_line_bit(budget_line line) {
	return uint32_t(1) << uint32_t(line);
}
template<typename... T>
constexpr uint32_t budget_line_mask(T... lines) {
	return (budget_line_bit(lines) | ...);
}

inline constexpr uint32_t budget_tax_lines = budget_line_mask(budget_line::poor_tax, budget_line::middle_tax, budget_line::rich_tax);
inline constexpr uint32_t budget_tariff_lines = budget_line_mask(budget_line::tariffs_import, budget_line::tariffs_export);
inline constexpr uint32_t budget_income_lines = budget_tax_lines | budget_line_bit(budget_line::gold);
// if there is not enough money, this is the order: interest, administration, goods for the forces, pay of the soldiers, other expenses
inline constexpr uint32_t budget_supply_lines = budget_line_mask(budget_line::army, budget_line::navy, budget_line::overseas);
inline constexpr uint32_t budget_other_lines = budget_line_mask(budget_line::construction, budget_line::education, budget_line::social,
	budget_line::domestic_investment, budget_line::stockpile_filling);
inline constexpr uint32_t budget_expense_lines = budget_line_mask(budget_line::interest, budget_line::administration, budget_line::military)
	| budget_supply_lines | budget_other_lines;
// their cost is a share of the daily income
inline constexpr uint32_t budget_service_lines = budget_line_mask(budget_line::education, budget_line::administration, budget_line::social,
	budget_line::domestic_investment);
// everything that is bought in the section of the national stockpile
inline constexpr uint32_t budget_stockpile_lines = budget_line_mask(budget_line::army, budget_line::navy, budget_line::construction,
	budget_line::overseas, budget_line::stockpile_filling);
inline constexpr uint32_t budget_all_lines = (uint32_t(1) << uint32_t(budget_line::count)) - 1;

// an expense that is paid up to this part counts as paid
inline constexpr float budget_fully_paid = 0.995f;

inline bool budget_line_is_in(budget_line line, uint32_t lines) {
	return (lines & budget_line_bit(line)) != 0;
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

// what the money of a line is for
inline std::string_view budget_line_description(budget_line line) {
	switch(line) {
	case budget_line::poor_tax:
		return "Takes a part of the money of the poor strata every day. The more you take, the less these POPs can buy.";
	case budget_line::middle_tax:
		return "Takes a part of the money of the middle strata every day. The more you take, the less these POPs can buy.";
	case budget_line::rich_tax:
		return "Takes a part of the money of the rich strata every day. The more you take, the less these POPs can buy and invest.";
	case budget_line::tariffs_import:
		return "A tax on the goods that come from other countries. At 100% it is up to a quarter of their price. High tariffs protect your producers, but fewer goods arrive and your POPs and factories pay more for them.";
	case budget_line::tariffs_export:
		return "A tax on the goods that are sold to other countries. At 100% it is up to a quarter of their price. High tariffs keep more goods at home, but your producers sell less abroad.";
	case budget_line::army:
		return "Buys the supplies of your regiments. They need them to recover their organisation and to replace their losses. To get more soldiers, raise the Military Spending.";
	case budget_line::navy:
		return "Buys the supplies of your ships. They need them to recover their organisation and to be repaired in port.";
	case budget_line::construction:
		return "Buys the goods for everything that you are building: regiments, ships, forts, railroads, naval bases and factories. At 50% only half of the goods are bought every day, and the works take longer.";
	case budget_line::education:
		return "Pays the schools. They raise the literacy of the POPs of your primary and accepted cultures. High spending also leads more POPs to become clergymen.";
	case budget_line::administration:
		return "Pays the officials of the state. They slowly extend its control over the provinces: you collect more taxes and tariffs, fight crime better and build at a lower cost. With less money, your taxes fall little by little. They are always paid first.";
	case budget_line::social:
		return "Pays the pensions and the unemployment benefits of your social reforms.";
	case budget_line::military:
		return "The pay of your soldiers and officers. The higher it is, the more POPs become soldiers and officers.";
	case budget_line::domestic_investment:
		return "Gives money to your capitalists and aristocrats. They live better and invest a part of it in new factories and railroads, if you are civilized and your economic policy allows it.";
	case budget_line::overseas:
		return "Goods for your provinces on other continents. As in the original game, they are always bought. Without such provinces nothing is spent.";
	case budget_line::stockpile_filling:
		return "Goods for the reserves of the state, as you set them in the trade window.";
	case budget_line::interest:
		return "Interest on your debt.";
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
	default:
		return settings.domestic_investment;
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
// here. A slider that is being dragged changes it too, so that all the amounts follow the mouse.
struct budget_projection {
	using amounts = std::array<float, budget_line_count>;

	amounts full{}; // with the slider at 100%, or the present amount if the line has no slider
	amounts wanted{}; // with the slider where it is
	amounts current{}; // what is really collected or paid
	std::array<int32_t, budget_slider_count> settings{};
	std::array<float, 3> collected_share{}; // part of the tax of each strata that reaches the treasury
	std::array<welfare_sizes, 3> welfare{}; // by strata
	economy::budget_levels paid;
	float treasury = 0.0f;
	float debt = 0.0f;
	float credit = 0.0f; // what can still be borrowed
	float controlled_population = 0.0f; // from 0 to 1

	static float sum(amounts const& values, uint32_t lines) {
		float total = 0.0f;
		for(size_t i = 0; i < budget_line_count; ++i) {
			if(budget_line_is_in(budget_line(i), lines))
				total += values[i];
		}
		return total;
	}
	// what changes the treasury (or the debt) every day
	float balance() const {
		return sum(current, budget_all_lines & ~budget_expense_lines) - sum(current, budget_expense_lines);
	}
	float borrowed() const {
		return std::max(0.0f, sum(current, budget_expense_lines) - treasury);
	}
	// the part of an expense that can be paid
	float paid_part(budget_line line) const {
		if(line == budget_line::administration)
			return paid.administration;
		if(budget_line_is_in(line, budget_supply_lines))
			return paid.supplies;
		if(line == budget_line::military)
			return paid.soldiers;
		return budget_line_is_in(line, budget_other_lines) ? paid.others : 1.0f;
	}
	bool is_paid(budget_line line) const {
		return wanted[size_t(line)] < 0.005f || paid_part(line) >= budget_fully_paid;
	}
	// an expense that does not exist in this country, whatever its slider says
	bool is_useless(budget_line line) const {
		return budget_line_is_in(line, budget_service_lines & ~services);
	}

	void move_slider(budget_line line, int32_t setting) {
		settings[size_t(line)] = setting;
		recalculate();
	}

	void update(sys::state& state, dcon::nation_id n) {
		full.fill(0.0f);
		auto const amount = [&](budget_line line) -> float& { return full[size_t(line)]; };
		treasury = std::max(0.0f, state.world.nation_get_stockpiles(n, economy::money));
		debt = state.world.nation_get_local_loan(n);
		credit = economy::can_take_loans(state, n) ? std::max(0.0f, economy::max_loan(state, n) - debt) : 0.0f;

		// taxes
		std::array<float, 3> tax_base{};
		float population = 0.0f;
		float controlled = 0.0f;
		for(auto po : state.world.nation_get_province_ownership(n)) {
			dcon::province_id const province = po.get_province().id;
			auto const tax = economy::explain_tax_income_local(state, n, province);
			tax_base[0] += tax.poor_potential;
			tax_base[1] += tax.mid_potential;
			tax_base[2] += tax.rich_potential;
			amount(budget_line::poor_tax) += tax.poor_potential * tax.local_multiplier;
			amount(budget_line::middle_tax) += tax.mid_potential * tax.local_multiplier;
			amount(budget_line::rich_tax) += tax.rich_potential * tax.local_multiplier;

			auto const people = state.world.province_get_demographics(province, demographics::total);
			population += people;
			controlled += people * std::min(1.0f, state.world.province_get_control_ratio(province));
		}
		for(size_t i = 0; i < tax_base.size(); ++i)
			collected_share[i] = tax_base[i] > 0.0f ? full[i] / tax_base[i] : 0.0f;
		controlled_population = population > 0.0f ? controlled / population : 0.0f;

		amount(budget_line::tariffs_import) = economy::full_duty_income(state, n, true);
		amount(budget_line::tariffs_export) = economy::full_duty_income(state, n, false);
		amount(budget_line::gold) = economy::estimate_gold_income(state, n);
		amount(budget_line::diplomatic_balance) = economy::estimate_diplomatic_balance(state, n);

		// goods and soldiers
		amount(budget_line::army) = economy::estimate_land_spending(state, n);
		amount(budget_line::navy) = economy::estimate_naval_spending(state, n);
		amount(budget_line::construction) = economy::full_construction_spending(state, n);
		amount(budget_line::military) = economy::estimate_pop_payouts_by_income_type(state, n, culture::income_type::military);
		amount(budget_line::overseas) = economy::estimate_overseas_penalty_spending(state, n);
		amount(budget_line::stockpile_filling) = economy::estimate_stockpile_filling_spending(state, n);
		amount(budget_line::interest) = economy::interest_payment(state, n);

		// the cost of the services follows the income
		auto const pensions = std::max(0.0f, state.world.nation_get_modifier_values(n, sys::national_mod_offsets::pension_level));
		auto const benefits = std::max(0.0f, state.world.nation_get_modifier_values(n, sys::national_mod_offsets::unemployment_benefit));
		auto const investors = state.world.nation_get_demographics(n, demographics::to_key(state, state.culture_definitions.capitalists))
			+ state.world.nation_get_demographics(n, demographics::to_key(state, state.culture_definitions.aristocrat));
		services = budget_line_mask(budget_line::education, budget_line::administration);
		if(pensions + benefits > 0.0f)
			services |= budget_line_bit(budget_line::social);
		if(investors > 0.0f)
			services |= budget_line_bit(budget_line::domestic_investment);

		auto present = current_budget_settings(state, n);
		for(size_t i = 0; i < budget_slider_count; ++i)
			settings[i] = int32_t(budget_setting(present, budget_line(i)));

		// the game calculates the cost of the services with the income of the last day
		income_correction = 0.0f;
		recalculate();
		income_correction = economy::daily_income_of_player(state, n) - sum(wanted, budget_all_lines & ~budget_expense_lines);
		recalculate();
	}

	void update_welfare(sys::state& state, dcon::nation_id n) {
		for(auto& w : welfare)
			w.fill(0.0f);
		for(auto po : state.world.nation_get_province_ownership(n)) {
			for(auto pl : po.get_province().get_pop_location()) {
				dcon::pop_id const pop = pl.get_pop().id;
				auto const strata = size_t(state.world.pop_type_get_strata(state.world.pop_get_poptype(pop)));
				if(strata < welfare.size())
					welfare[strata][pop_welfare_group(state, pop)] += state.world.pop_get_size(pop);
			}
		}
	}

private:
	uint32_t services = 0; // the services that cost something in this country
	float income_correction = 0.0f;

	// the part of the full amount that the slider of a line asks for
	float slider_share(budget_line line) const {
		if(size_t(line) >= budget_slider_count)
			return 1.0f;
		auto const share = float(settings[size_t(line)]) / 100.0f;
		return line == budget_line::military ? share * share : share; // the pay grows with the square of the setting
	}
	void apply_sliders(uint32_t lines) {
		for(size_t i = 0; i < budget_line_count; ++i) {
			if(budget_line_is_in(budget_line(i), lines))
				wanted[i] = full[i] * slider_share(budget_line(i));
		}
	}

	void recalculate() {
		constexpr auto income_lines = budget_all_lines & ~budget_expense_lines;
		apply_sliders(income_lines);
		auto const income = std::max(0.0f, sum(wanted, income_lines) + income_correction);
		for(size_t i = 0; i < budget_line_count; ++i) {
			if(budget_line_is_in(budget_line(i), budget_service_lines))
				full[i] = !budget_line_is_in(budget_line(i), services) ? 0.0f
					: income * (budget_line(i) == budget_line::administration ? economy::player_administration_share : economy::player_service_share);
		}
		apply_sliders(budget_expense_lines);

		auto const money = std::max(0.0f, treasury - wanted[size_t(budget_line::interest)]) + credit;
		paid = economy::share_money(money, wanted[size_t(budget_line::administration)], sum(wanted, budget_supply_lines),
			wanted[size_t(budget_line::military)], sum(wanted, budget_other_lines));
		for(size_t i = 0; i < budget_line_count; ++i)
			current[i] = wanted[i] * paid_part(budget_line(i));
	}
};

inline std::string whole_percentage(float share) {
	return std::to_string(int32_t(share * 100.0f + 0.5f)) + "%";
}

inline void add_budget_text(sys::state& state, text::columnar_layout& contents, std::string const& sentence, text::text_color color = text::text_color::white) {
	auto box = text::open_layout_box(contents, 0);
	text::add_to_layout_box(state, contents, box, sentence, color);
	text::close_layout_box(contents, box);
}

// what the money of a line is for, what it costs and what it does at the moment
inline void describe_budget_line(sys::state& state, text::columnar_layout& contents, budget_projection const& projection, budget_line line) {
	auto const n = state.local_player_nation;
	add_budget_text(state, contents, std::string(budget_line_description(line)));

	if(line == budget_line::social && projection.is_useless(line)) {
		add_budget_text(state, contents, "You have no such reforms yet, so nothing is spent.", text::text_color::yellow);
		return;
	}
	if(line == budget_line::domestic_investment && projection.is_useless(line)) {
		add_budget_text(state, contents, "You have no capitalists or aristocrats, so nothing is spent.", text::text_color::yellow);
		return;
	}

	if(budget_line_is_in(line, budget_tax_lines)) {
		add_budget_text(state, contents, "At the moment " + whole_percentage(projection.collected_share[size_t(line)])
			+ " of this tax reaches the treasury. It depends on your tax efficiency and on the control of your administration over the provinces.");
	} else if(line == budget_line::administration) {
		auto const setting = projection.settings[size_t(line)]; // see nations::update_administrative_efficiency
		add_budget_text(state, contents, "They control " + whole_percentage(projection.controlled_population) + " of your population. "
			+ (setting > 0 ? "This setting slowly brings it to " + std::to_string(setting) + (setting < 100 ? "% or more." : "%.") : std::string("Without pay they slowly lose it.")));
	} else if(line == budget_line::domestic_investment) {
		add_budget_text(state, contents, "They have saved " + text::format_money(state.world.nation_get_private_investment(n)) + " to build with.");
	} else if(line == budget_line::military) {
		// the conditions of the POPs take this setting for the full pay
		auto const full_effect = int32_t(100.0f / std::max(state.defines.alice_military_spending_trigger_div, 1.0f));
		add_budget_text(state, contents, (full_effect < 100 ? "This effect is complete at " + std::to_string(full_effect) + "%: above it they only earn more. " : std::string())
			+ "At 50% they get a quarter of the full pay.");
	} else if((line == budget_line::army || line == budget_line::navy) && projection.full[size_t(line)] > 0.0f) {
		auto const is_army = line == budget_line::army;
		auto const supplies = is_army ? state.world.nation_get_effective_land_spending(n) : state.world.nation_get_effective_naval_spending(n);
		auto const bought = state.world.nation_get_spending_level(n)
			* float(is_army ? state.world.nation_get_land_spending(n) : state.world.nation_get_naval_spending(n)) / 100.0f;
		add_budget_text(state, contents, std::string(is_army ? "Your regiments" : "Your ships") + " got " + whole_percentage(supplies) + " of their supplies yesterday."
			+ (supplies < bought - 0.02f ? " Some of the goods are not for sale: without them they get at least half." : ""));
	}

	if(budget_line_is_in(line, budget_expense_lines) && size_t(line) < budget_slider_count) {
		auto const highest = text::format_money(projection.full[size_t(line)]);
		add_budget_text(state, contents, line == budget_line::administration
			? "At 100% it costs half of your daily income: " + highest + "."
			: budget_line_is_in(line, budget_service_lines)
				? "At 100% it costs a third of your daily income: " + highest + "."
				: "At 100% it costs " + highest + " a day.");
		if(!projection.is_paid(line)) {
			add_budget_text(state, contents, "There is not enough money: only " + whole_percentage(projection.paid_part(line)) + " of it is paid.", text::text_color::red);
		}
	}
}

// all the lines of the budget, as in the original tooltip of the treasury
inline void describe_budget(sys::state& state, text::columnar_layout& contents, budget_projection const& projection) {
	auto const add_amount = [&](std::string const& name, float amount, int32_t indent) {
		auto box = text::open_layout_box(contents, indent);
		text::add_to_layout_box(state, contents, box, name);
		text::add_space_to_layout_box(state, contents, box);
		text::add_to_layout_box(state, contents, box, text::format_money(amount), amount < 0.0f ? text::text_color::red : text::text_color::green);
		text::close_layout_box(contents, box);
	};
	constexpr auto income_lines = budget_all_lines & ~budget_expense_lines;
	auto const add_group = [&](std::string_view key, uint32_t lines, float sign) {
		add_amount(text::produce_simple_string(state, key) + ":", sign * budget_projection::sum(projection.current, lines), 0);
		for(size_t i = 0; i < budget_line_count; ++i) {
			auto const amount = projection.current[i];
			if(budget_line_is_in(budget_line(i), lines) && std::abs(amount) >= 0.005f)
				add_amount(budget_line_label(state, budget_line(i)), sign * amount, 15);
		}
	};
	add_group("budget_daily_income", income_lines, 1.0f);
	add_group("budget_daily_expenses", budget_expense_lines, -1.0f);
	add_amount(text::produce_simple_string(state, "budget_daily_balance") + ":", projection.balance(), 0);
}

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
		auto const for_sale = value > 0.0f ? cost / value : 1.0f;
		if(for_sale < budget_fully_paid) {
			text::add_space_to_layout_box(state, contents, box);
			text::add_to_layout_box(state, contents, box, whole_percentage(for_sale) + " for sale", for_sale < 0.5f ? text::text_color::red : text::text_color::orange);
		}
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

	void on_create(sys::state& state) noexcept override {
		scrollbar::on_create(state);
		// a tooltip here would cover the percentage while the arrow is used
		if(left)
			left->has_explanation = false;
		if(right)
			right->has_explanation = false;
	}
	void on_value_change(sys::state& state, int32_t v) noexcept override {
		announce(state, v);
	}
	// also called after a click on one of the arrows
	void on_drag_finish(sys::state& state) noexcept override {
		state.ui_state.last_tooltip = nullptr; // it comes back after dragging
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

		if(state.ui_state.drag_target != slider && !is_held()) {
			auto present = current_budget_settings(state, n);
			update_raw_value(state, int32_t(budget_setting(present, Line)));
			sent_value = stored_value;
		}
		if(projection && projection->settings[size_t(Line)] != stored_value)
			announce(state, stored_value);
	}

	void tooltip_position(sys::state& state, int32_t x, int32_t y, int32_t& ident, urect& subrect) noexcept override {
		scrollbar::tooltip_position(state, x, y, ident, subrect);
		// the percentage and the amount of a tax are below its slider: the tooltip begins after them
		if constexpr(Line == budget_line::poor_tax || Line == budget_line::middle_tax || Line == budget_line::rich_tax)
			subrect.size.y = 54;
	}
	// while the slider is dragged nothing covers the amounts, which follow the mouse
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return state.ui_state.drag_target == slider ? tooltip_behavior::no_tooltip : tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto const n = state.local_player_nation;
		{
			auto box = text::open_layout_box(contents, 0);
			text::add_to_layout_box(state, contents, box, budget_line_label(state, Line), text::text_color::yellow);
			text::add_space_to_layout_box(state, contents, box);
			text::localised_single_sub_box(state, contents, box, "alice_budget_setting_percent", text::variable_type::perc, text::int_percentage{ stored_value });
			if(projection) {
				text::add_space_to_layout_box(state, contents, box);
				text::add_to_layout_box(state, contents, box, text::format_money(projection->current[size_t(Line)]) + " a day.");
			}
			text::close_layout_box(contents, box);
		}
		if(projection)
			describe_budget_line(state, contents, *projection, Line);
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
			projection->move_slider(Line, v);
		send(state, parent, budget_slider_signal{ Line, v });
		state.ui_state.last_tooltip = nullptr; // the tooltip shows the new setting at once
	}
};

// the name or the icon of a line, that explains what its money is for
template<class element_type>
class budget_explained : public element_type {
public:
	budget_projection const* projection = nullptr;
	budget_line line = budget_line::poor_tax;

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto box = text::open_layout_box(contents, 0);
		text::add_to_layout_box(state, contents, box, budget_line_title(state, line), text::text_color::yellow);
		text::close_layout_box(contents, box);
		if(projection)
			describe_budget_line(state, contents, *projection, line);
	}
};

// the name of a line in a place where the .gui file has another text
class budget_line_name_text : public budget_explained<simple_text_element_base> {
public:
	void on_update(sys::state& state) noexcept override {
		set_text(state, budget_line_title(state, line));
	}
};

// position of one slider, in percent; red if there is not enough money for it
class budget_setting_text : public budget_explained<color_text_element> {
public:
	void refresh(sys::state& state) {
		if(!projection)
			return;
		color = projection->is_paid(line) ? text::text_color::black : text::text_color::dark_red;
		set_text(state, std::to_string(projection->settings[size_t(line)]) + "%");
	}
	void on_update(sys::state& state) noexcept override {
		refresh(state);
	}
	message_result set(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<budget_slider_signal>()) {
			refresh(state);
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
	bool hidden_if_empty = false;

	float line_amount(budget_line line) const {
		auto const value = projection->current[size_t(line)];
		return style == budget_amount_style::balance && budget_line_is_in(line, budget_expense_lines) ? -value : value;
	}

	void refresh(sys::state& state) {
		if(!projection)
			return;
		float total = 0.0f;
		for(size_t i = 0; i < budget_line_count; ++i) {
			if(budget_line_is_in(budget_line(i), lines))
				total += line_amount(budget_line(i));
		}
		auto const gain = style == budget_amount_style::expense ? -total : total;
		if(std::abs(gain) < 0.005f)
			color = text::text_color::black;
		else
			color = gain > 0.0f ? text::text_color::dark_green : text::text_color::dark_red;
		set_text(state, hidden_if_empty && std::abs(gain) < 0.005f ? std::string() : text::format_money(total));
	}

	void on_update(sys::state& state) noexcept override {
		refresh(state);
	}
	message_result set(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<budget_slider_signal>()) {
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
			if(!budget_line_is_in(line, lines))
				continue;
			auto const amount = line_amount(line);
			if(std::abs(amount) < 0.005f && lines != budget_line_bit(line) && projection->is_paid(line))
				continue;
			auto const gain = style == budget_amount_style::expense ? -amount : amount;
			auto box = text::open_layout_box(contents, 0);
			text::add_to_layout_box(state, contents, box, budget_line_label(state, line));
			text::add_space_to_layout_box(state, contents, box);
			text::add_to_layout_box(state, contents, box, text::format_money(amount),
				gain < 0.0f ? text::text_color::red : text::text_color::green);
			if(!projection->is_paid(line)) {
				text::add_space_to_layout_box(state, contents, box);
				text::add_to_layout_box(state, contents, box, "(only " + whole_percentage(projection->paid_part(line)) + " of "
					+ text::format_money(projection->wanted[i]) + ")", text::text_color::orange);
			}
			text::close_layout_box(contents, box);
		}
	}
};

// one sentence that says whether there is enough money for everything
class budget_status_text : public color_text_element {
public:
	budget_projection const* projection = nullptr;

	void refresh(sys::state& state) {
		if(!projection)
			return;
		auto const& paid = projection->paid;
		auto const balance = projection->balance();
		auto const borrowed = projection->borrowed();

		color = text::text_color::dark_red;
		if(paid.administration < budget_fully_paid) {
			set_text(state, "The administration gets only " + whole_percentage(paid.administration) + ", the rest nothing.");
		} else if(paid.supplies < budget_fully_paid) {
			set_text(state, "Army and navy get only " + whole_percentage(paid.supplies) + " of their supplies.");
		} else if(paid.soldiers < budget_fully_paid) {
			set_text(state, "The soldiers get only " + whole_percentage(paid.soldiers) + " of their pay, the rest nothing.");
		} else if(paid.others < budget_fully_paid) {
			set_text(state, "Army and navy are paid, but only " + whole_percentage(paid.others) + " of the rest.");
		} else if(borrowed >= 0.005f) {
			set_text(state, text::format_money(borrowed) + " a day are borrowed to pay everything.");
		} else if(balance <= -0.005f) {
			auto const days = int32_t(std::min(projection->treasury / -balance, 99999.0f));
			color = days < 365 ? text::text_color::dark_red : text::text_color::black;
			set_text(state, "Everything is paid. The treasury lasts " + (days < 730 ? std::to_string(days) + " days." : std::to_string(days / 365) + " years."));
		} else {
			color = text::text_color::dark_green;
			set_text(state, projection->debt > 0.005f ? "Everything is paid. The rest pays the debt back." : "Everything is paid.");
		}
	}
	void on_update(sys::state& state) noexcept override {
		refresh(state);
	}
	message_result set(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<budget_slider_signal>()) {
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
		add_budget_text(state, contents, "The income of the day goes to the treasury, and the expenses are paid from it. What is not spent stays there.");
		add_budget_text(state, contents, "If the treasury is not enough, this is the order in which they are paid:");
		auto const add_group = [&](std::string const& name, float part) {
			auto box = text::open_layout_box(contents, 15);
			text::add_to_layout_box(state, contents, box, name);
			text::add_space_to_layout_box(state, contents, box);
			text::add_to_layout_box(state, contents, box, whole_percentage(part), part < budget_fully_paid ? text::text_color::red : text::text_color::green);
			text::close_layout_box(contents, box);
		};
		add_group("1. Administration:", projection->paid.administration);
		add_group("2. Supplies of the army and the navy:", projection->paid.supplies);
		add_group("3. Pay of the soldiers:", projection->paid.soldiers);
		add_group("4. Everything else, in equal parts:", projection->paid.others);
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

inline bool budget_is_bankrupt(sys::state& state, dcon::nation_id n) {
	auto const until = state.world.nation_get_bankrupt_until(n);
	return until && state.current_date < until;
}

// In this game the missing money is borrowed and paid back automatically: the button of the original window allows it or not
class budget_loans_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto const n = state.local_player_nation;
		disabled = budget_is_bankrupt(state, n) || economy::max_loan(state, n) <= 0.0f;
		set_button_text(state, state.world.nation_get_is_debt_spending(n) ? "Stop Loans" : "Allow Loans");
	}
	void button_action(sys::state& state) noexcept override {
		command::enable_debt(state, state.local_player_nation, !state.world.nation_get_is_debt_spending(state.local_player_nation));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto const n = state.local_player_nation;
		if(budget_is_bankrupt(state, n)) {
			text::add_line(state, contents, "alice_currently_bankrupt", text::variable_type::x, state.world.nation_get_bankrupt_until(n));
			return;
		}
		if(economy::max_loan(state, n) <= 0.0f) {
			text::add_line(state, contents, "alice_no_loans_possible");
			return;
		}
		auto const rate = std::max(0.01f, (state.world.nation_get_modifier_values(n, sys::national_mod_offsets::loan_interest) + 1.0f) * state.defines.loan_base_interest);
		add_budget_text(state, contents, state.world.nation_get_is_debt_spending(n) ? "Loans are allowed." : "Loans are not allowed.", text::text_color::yellow);
		add_budget_text(state, contents, "If they are allowed, the money that is missing for your expenses is borrowed every day. The debt is paid back every day with the money that is left.");
		add_budget_text(state, contents, "You can owe up to " + text::format_money(economy::max_loan(state, n)) + ". The interest is " + text::format_percentage(rate, 1)
			+ " of the debt a month. If you cannot pay it and the debt is above the limit, you go bankrupt.");
	}
};

// what the button of the loans means at the moment
class budget_loans_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto const n = state.local_player_nation;
		auto const limit = economy::max_loan(state, n);
		if(budget_is_bankrupt(state, n) || limit <= 0.0f)
			set_text(state, "Nobody lends us money now.");
		else if(state.world.nation_get_is_debt_spending(n))
			set_text(state, "Missing money is borrowed, up to " + text::format_money(limit) + ".");
		else
			set_text(state, "Missing money is not borrowed.");
	}
};

// the general text of the debt looks for a treasury below zero, which does not exist in this game
class budget_debt_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		set_text(state, text::format_money(state.world.nation_get_local_loan(state.local_player_nation)));
	}
};

class budget_window : public window_element_base {
	budget_projection projection;
	// elements of the .gui file that are used as models for the additional ones
	dcon::gui_def_id percentage_definition;
	dcon::gui_def_id header_definition;
	dcon::gui_def_id tariff_slider_definition;
	dcon::gui_def_id small_text_definition;
	dcon::gui_def_id small_right_text_definition;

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
	std::unique_ptr<budget_explained<element_type>> make_explained(sys::state& state, dcon::gui_def_id id, budget_line line) {
		auto ptr = make_element_by_type<budget_explained<element_type>>(state, id);
		ptr->projection = &projection;
		ptr->line = line;
		return ptr;
	}

	void add_percentage(sys::state& state, budget_line line, int16_t x, int16_t y, int16_t width) {
		if(!percentage_definition)
			return;
		auto ptr = make_element_by_type<budget_setting_text>(state, percentage_definition);
		ptr->projection = &projection;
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
			ptr->set_width(140);
			place(*ptr, 729, 498);
			add_child_to_front(std::move(ptr));
		}

		// the row of the subsidies to the industry, which do not exist in this game
		add_percentage(state, budget_line::domestic_investment, 868, 49, 37);
		if(auto ptr = make_element_by_type<budget_slider<budget_line::domestic_investment>>(state, "alice_domestic_investment_slider")) {
			ptr->projection = &projection;
			ptr->set_width(153);
			place(*ptr, 722, 49);
			add_child_to_front(std::move(ptr));
		}

		if(small_right_text_definition) { // under the name of the balance
			auto ptr = make_element_by_type<budget_status_text>(state, small_right_text_definition);
			ptr->projection = &projection;
			place(*ptr, 512, 603);
			ptr->base_data.size.x = 290;
			add_child_to_front(std::move(ptr));
		}
		if(small_text_definition) { // beside the button of the loans
			auto ptr = make_element_by_type<budget_loans_text>(state, small_text_definition);
			place(*ptr, 250, 593);
			ptr->base_data.size.x = 236;
			add_child_to_front(std::move(ptr));
		}

		set_visible(state, false);
	}

	// runs before the updates of the elements in the window
	void on_update(sys::state& state) noexcept override {
		projection.update(state, state.local_player_nation);
		projection.update_welfare(state, state.local_player_nation);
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
		} else if(name == "icon_6") {
			return make_explained<image_element_base>(state, id, budget_line::domestic_investment);
		} else if(name == "icon_7") {
			return make_explained<image_element_base>(state, id, budget_line::education);
		} else if(name == "icon_8") {
			return make_explained<image_element_base>(state, id, budget_line::administration);
		} else if(name == "icon_9") {
			return make_explained<image_element_base>(state, id, budget_line::social);
		} else if(name == "icon_10") {
			return make_explained<image_element_base>(state, id, budget_line::military);
		} else if(name == "ind_sub_desc") {
			auto ptr = make_element_by_type<budget_line_name_text>(state, id);
			ptr->projection = &projection;
			ptr->line = budget_line::domestic_investment;
			return ptr;
		} else if(name == "mil_cost_desc") {
			small_text_definition = id;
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
			ptr->set_width(140);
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
			return make_wide_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::domestic_investment));
		} else if(name == "nat_stock_val") { // goods for the reserves
			auto ptr = make_amount(state, id, budget_amount_style::expense, budget_line_bit(budget_line::stockpile_filling));
			ptr->hidden_if_empty = true;
			return ptr;
		} else if(name == "nat_stock_est") {
			return make_wide_amount(state, id, budget_amount_style::expense, budget_stockpile_lines);
		} else if(name == "mil_cost_val") {
			small_right_text_definition = id;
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
			return make_amount(state, id, budget_amount_style::income, budget_tariff_lines);
		} else if(name == "diplomatic_balance") {
			auto ptr = make_element_by_type<budget_diplomatic_balance_text>(state, id);
			ptr->projection = &projection;
			ptr->style = budget_amount_style::balance;
			ptr->lines = budget_line_bit(budget_line::diplomatic_balance);
			return ptr;
		} else if(name == "balance_desc") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			place(*ptr, 608, 579); // leaves room for the sentence below it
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
			return make_element_by_type<budget_debt_text>(state, id);
		} else if(name == "interest_val") {
			return make_element_by_type<nation_budget_interest_text>(state, id);
		} else if(name == "takenloans_text") { // title of the list: there are no loans to other countries
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			ptr->base_data.position.x = 198;
			ptr->base_data.size.x = 293;
			ptr->on_reset_text(state);
			return ptr;
		} else if(name == "take_loan") {
			return make_element_by_type<budget_loans_button>(state, id);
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
		} else if(name == "tariff_mid" || name == "tab_takenloans" || name == "tab_givenloans" || name == "givenloans_text"
			|| name == "repay_loan" || name == "gunboat_alert") {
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
