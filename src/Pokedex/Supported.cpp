#include <Types/Enums/Ability.hpp>
#include <Types/Enums/Item.hpp>
#include <Types/Enums/Move.hpp>
#include <Types/Enums/Species.hpp>
#include <array>

#include "Pokedex.hpp"

namespace pokesim {
namespace dex {
static constexpr std::array<Species, 16U> SUPPORTED_SPECIES{
  Species::DITTO,
  Species::AMPHAROS,
  Species::GARDEVOIR,
  Species::CLAYDOL,
  Species::EMPOLEON,
  Species::MAGNEZONE,
  Species::BRAVIARY,
  Species::PANGORO,
  Species::AEGISLASH,
  Species::SHIELD_AEGISLASH,
  Species::BLADE_AEGISLASH,
  Species::DECIDUEYE,
  Species::HISUIAN_DECIDUEYE,
  Species::RIBOMBEE,
  Species::GRIMMSNARL,
  Species::DRAGAPULT,
};

static constexpr std::array<Move, 43U> SUPPORTED_MOVES{
  Move::AGILITY,        Move::ALLY_SWITCH,    Move::AMNESIA,      Move::BUBBLE,       Move::BULK_UP,
  Move::CHILLING_WATER, Move::CLOSE_COMBAT,   Move::CONFIDE,      Move::DOUBLE_TEAM,  Move::EARTHQUAKE,
  Move::FLASH_CANNON,   Move::FURY_ATTACK,    Move::GLARE,        Move::GROWL,        Move::HEAT_WAVE,
  Move::HONE_CLAWS,     Move::HOWL,           Move::IRON_DEFENSE, Move::KINGS_SHIELD, Move::KNOCK_OFF,
  Move::LEAFAGE,        Move::LOW_SWEEP,      Move::MOONBLAST,    Move::MUD_SLAP,     Move::NASTY_PLOT,
  Move::NOBLE_ROAR,     Move::QUICK_ATTACK,   Move::QUIVER_DANCE, Move::RAZOR_LEAF,   Move::REFLECT,
  Move::REVERSAL,       Move::SPIRIT_SHACKLE, Move::SPLASH,       Move::SURF,         Move::SWIFT,
  Move::SWORDS_DANCE,   Move::TACKLE,         Move::THUNDERBOLT,  Move::TRANSFORM,    Move::TRIPLE_ARROWS,
  Move::VOLT_SWITCH,    Move::WILL_O_WISP,    Move::ZAP_CANNON,
};

static constexpr std::array<Ability, 20U> SUPPORTED_ABILITIES{
  Ability::ANALYTIC, Ability::CLEAR_BODY,  Ability::COMPETITIVE, Ability::DEFIANT,       Ability::HONEY_GATHER,
  Ability::IMPOSTER, Ability::INFILTRATOR, Ability::IRON_FIST,   Ability::LEVITATE,      Ability::LONG_REACH,
  Ability::OVERGROW, Ability::PLUS,        Ability::PRANKSTER,   Ability::STANCE_CHANGE, Ability::SCRAPPY,
  Ability::STATIC,   Ability::SWEET_VEIL,  Ability::SYNCHRONIZE, Ability::TORRENT,       Ability::TRACE,
};

static constexpr std::array<Item, 14U> SUPPORTED_ITEMS{
  Item::NO_ITEM,
  Item::ASSAULT_VEST,
  Item::BRIGHT_POWDER,
  Item::CHOICE_SCARF,
  Item::CHOICE_SPECS,
  Item::FOCUS_SASH,
  Item::KINGS_ROCK,
  Item::LIFE_ORB,
  Item::LUM_BERRY,
  Item::METRONOME,
  Item::MIRROR_HERB,
  Item::QUICK_CLAW,
  Item::QUICK_POWDER,
  Item::ROCKY_HELMET,
};
}  // namespace dex

types::listReference<dex::Species> Pokedex::supportedSpecies(GameMechanics) {
  return {dex::SUPPORTED_SPECIES};
}

types::listReference<dex::Item> Pokedex::supportedItems(GameMechanics) {
  return {dex::SUPPORTED_ITEMS};
}

types::listReference<dex::Move> Pokedex::supportedMoves(GameMechanics) {
  return {dex::SUPPORTED_MOVES};
}

types::listReference<dex::Ability> Pokedex::supportedAbilities(GameMechanics) {
  return {dex::SUPPORTED_ABILITIES};
}
}  // namespace pokesim
