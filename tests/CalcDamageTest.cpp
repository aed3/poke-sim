#include "Tests.hpp"

namespace pokesim {
namespace {
const DamageRollKind AVERAGE_DAMAGE = DamageRollKind::AVERAGE_DAMAGE;
const DamageRollKind MIN_DAMAGE = DamageRollKind::MIN_DAMAGE;
const DamageRollKind MAX_DAMAGE = DamageRollKind::MAX_DAMAGE;
const DamageRollKind GUARANTEED_CRIT_CHANCE = DamageRollKind::GUARANTEED_CRIT_CHANCE;
const DamageRollKind NO_CRIT_CHANCE = DamageRollKind::NO_CRIT_CHANCE;
const DamageRollKind ALL_DAMAGE_ROLLS = DamageRollKind::ALL_DAMAGE_ROLLS;

const std::array<DamageRollKind, 25U> damageRollKindCombinations = {
  AVERAGE_DAMAGE,
  MIN_DAMAGE,
  MAX_DAMAGE,
  AVERAGE_DAMAGE | MIN_DAMAGE,
  AVERAGE_DAMAGE | MAX_DAMAGE,
  AVERAGE_DAMAGE | GUARANTEED_CRIT_CHANCE,
  AVERAGE_DAMAGE | NO_CRIT_CHANCE,
  MIN_DAMAGE | MAX_DAMAGE,
  MIN_DAMAGE | GUARANTEED_CRIT_CHANCE,
  MAX_DAMAGE | GUARANTEED_CRIT_CHANCE,
  MIN_DAMAGE | NO_CRIT_CHANCE,
  MAX_DAMAGE | NO_CRIT_CHANCE,
  AVERAGE_DAMAGE | MIN_DAMAGE | MAX_DAMAGE,
  AVERAGE_DAMAGE | MIN_DAMAGE | GUARANTEED_CRIT_CHANCE,
  AVERAGE_DAMAGE | MAX_DAMAGE | GUARANTEED_CRIT_CHANCE,
  MIN_DAMAGE | MAX_DAMAGE | GUARANTEED_CRIT_CHANCE,
  AVERAGE_DAMAGE | MIN_DAMAGE | MAX_DAMAGE | GUARANTEED_CRIT_CHANCE,
  AVERAGE_DAMAGE | MIN_DAMAGE | NO_CRIT_CHANCE,
  AVERAGE_DAMAGE | MAX_DAMAGE | NO_CRIT_CHANCE,
  MIN_DAMAGE | MAX_DAMAGE | NO_CRIT_CHANCE,
  AVERAGE_DAMAGE | MIN_DAMAGE | MAX_DAMAGE | NO_CRIT_CHANCE,
  AVERAGE_DAMAGE | MIN_DAMAGE | MAX_DAMAGE | GUARANTEED_CRIT_CHANCE | NO_CRIT_CHANCE,
  ALL_DAMAGE_ROLLS,
  ALL_DAMAGE_ROLLS | GUARANTEED_CRIT_CHANCE,
  ALL_DAMAGE_ROLLS | NO_CRIT_CHANCE,
};

struct IdealDamageValues {
  DamageRolls rolls;
  Damage average;
  Damage minDamage;
  Damage maxDamage;
  calc_damage::UsesUntilKo koUses;

  IdealDamageValues(std::vector<types::damage> _rolls, const calc_damage::UsesUntilKo& _koUses, types::damage _average)
      : rolls(_rolls), average({_average}), minDamage({_rolls[15]}), maxDamage({_rolls[0]}), koUses(_koUses) {}
};

struct VariableOptions {
 private:
  template <typename T>
  std::string optionalToString(std::optional<T> value) const {
    if (value.has_value()) {
      return std::to_string(value.value());
    }
    return "nullopt";
  }

 public:
  DamageRollOptions damageRollOptions;
  bool getKoUses = false;
  bool calculateUpToFoeHp = false;

  std::string values() const {
    std::string captured;

    captured += std::string("getKoUses := ") + (getKoUses ? "true" : "false") + "\n";
    captured += std::string("calculateUpToFoeHp := ") + (calculateUpToFoeHp ? "true" : "false") + "\n";
    captured +=
      "P1 DamageRollOptions := " + Catch::StringMaker<DamageRollKind>::convert(damageRollOptions.getP1()) + "\n";
    captured += "P2 DamageRollOptions := " + Catch::StringMaker<DamageRollKind>::convert(damageRollOptions.getP2());

    return captured;
  }
};

auto setOptions(TestSimulation& test) {
  VariableOptions variableOptions;
  variableOptions.getKoUses = GENERATE(false, true);
  variableOptions.calculateUpToFoeHp = GENERATE(false, true);
  variableOptions.damageRollOptions.setP1(GENERATE(from_range(damageRollKindCombinations)));
  variableOptions.damageRollOptions.setP2(GENERATE(from_range(damageRollKindCombinations)));
  return variableOptions;
}

bool isDamageKindCrit(DamageRollKind damageRollKind) {
  return (damageRollKind & GUARANTEED_CRIT_CHANCE) && !(damageRollKind & NO_CRIT_CHANCE);
}

void checkVerticalSliceDamageRolls(
  const DamageRolls& trueDamageRolls, const IdealDamageValues& idealDamageValues,
  const VariableOptions& variableOptions, DamageRollKind damageRollKind, types::stat targetHp) {
  if (damageRollKind & DamageRollKind::ALL_DAMAGE_ROLLS) {
    REQUIRE(trueDamageRolls.val.size() == idealDamageValues.rolls.val.size());
    for (types::damageRollIndex i = 0U; i < trueDamageRolls.val.size(); i++) {
      types::damage idealDamage = idealDamageValues.rolls.val[i].val;
      if (variableOptions.calculateUpToFoeHp) {
        idealDamage = std::min(idealDamage, targetHp);
      }
      REQUIRE(trueDamageRolls.val[i].val == idealDamage);
    }
  }

  if (damageRollKind & DamageRollKind::MAX_DAMAGE) {
    types::damage idealDamage = idealDamageValues.maxDamage.val;
    if (variableOptions.calculateUpToFoeHp) {
      idealDamage = std::min(idealDamage, targetHp);
    }
    REQUIRE(trueDamageRolls.max() == idealDamage);
  }

  if (damageRollKind & DamageRollKind::MIN_DAMAGE) {
    types::damage idealDamage = idealDamageValues.minDamage.val;
    if (variableOptions.calculateUpToFoeHp) {
      idealDamage = std::min(idealDamage, targetHp);
    }
    REQUIRE(trueDamageRolls.min() == idealDamage);
  }

  if (damageRollKind & DamageRollKind::AVERAGE_DAMAGE) {
    types::damage trueAverageDamage = calc_damage::averageOfDamageRolls(trueDamageRolls, damageRollKind);
    types::damage idealDamage = idealDamageValues.average.val;
    if (variableOptions.calculateUpToFoeHp) {
      idealDamage = std::min(idealDamage, targetHp);
    }
    REQUIRE(trueAverageDamage == idealDamage);
  }
}

void checkVerticalSliceKoUses(const calc_damage::UsesUntilKo& trueKoUses, const IdealDamageValues& idealDamageValues) {
  const auto& idealKoUses = idealDamageValues.koUses;

  REQUIRE(trueKoUses.minUses() == idealKoUses.val[0]);
  REQUIRE(trueKoUses.maxUses() == idealKoUses.val.back());
  REQUIRE(trueKoUses.guaranteedKo() == (idealKoUses.val.size() == 1U && idealKoUses.val[0].uses == 1U));

  REQUIRE(trueKoUses.val.size() == idealKoUses.val.size());
  for (types::damageRollIndex i = 0U; i < trueKoUses.val.size(); i++) {
    REQUIRE(trueKoUses.val[i] == idealKoUses.val[i]);
  }
}
}  // namespace

TEST_CASE("Calculate Damage: Ignore status moves", "[Simulation][CalculateDamage][SingleBattle]") {
  TestSimulation test{GameMechanics::SCARLET_VIOLET, BattleFormat::SINGLES};
  test.setupBattle(
    Turn{1U},
    test.side(test.pokemon(dex::Species::EMPOLEON, dex::Move::SPLASH)),
    test.side(test.pokemon(dex::Species::AMPHAROS, dex::Move::SPLASH)),
    CalcDamageInputInfo{
      Slot::P1A,
      Slot::P2A,
      {
        dex::Move::SPLASH,
        dex::Move::WILL_O_WISP,
        dex::Move::QUIVER_DANCE,
      }});

  test.calcDamageOptions().setDamageRollOptions({GENERATE(from_range(damageRollKindCombinations))});
  auto result = test.calculateDamage();
  result.damageRollResults().each([&test](types::entity entity, const DamageRolls& damageRolls) {
    REQUIRE(damageRolls.max() == Constants::Damage::IMMUNE);
    REQUIRE(damageRolls.min() == Constants::Damage::IMMUNE);
    REQUIRE(test.registry().all_of<calc_damage::tags::IgnoredStatusMove>(entity));
    REQUIRE_FALSE(test.registry().all_of<calc_damage::tags::DefenderImmune>(entity));
  });
}

TEST_CASE("Calculate Damage: Type Immunities", "[Simulation][CalculateDamage][SingleBattle][Immunities]") {
  TestSimulation test{GameMechanics::SCARLET_VIOLET, BattleFormat::SINGLES};
  test.setupBattle(
    Turn{1U},
    test.side(test.pokemon(dex::Species::AMPHAROS, dex::Move::TACKLE)),
    test.side(test.pokemon(dex::Species::DRAGAPULT, dex::Move::SPLASH)),
    CalcDamageInputInfo{
      Slot::P1A,
      Slot::P2A,
      {
        dex::Move::TACKLE,
        dex::Move::TRIPLE_ARROWS,
      }},
    CalcDamageInputInfo{
      Slot::P2A,
      Slot::P1A,
      {
        dex::Move::TACKLE,
        dex::Move::TRIPLE_ARROWS,
      }});

  test.calcDamageOptions().setDamageRollOptions({GENERATE(from_range(damageRollKindCombinations))});
  auto result = test.calculateDamage();
  types::registry& registry = test.registry();
  result.damageRollResults().each([&](types::entity entity, const DamageRolls& damageRolls) {
    types::entity defender = registry.get<calc_damage::Defender>(entity).val;

    if (registry.get<SpeciesName>(defender).val == dex::Species::DRAGAPULT) {
      REQUIRE(damageRolls.max() == Constants::Damage::IMMUNE);
      REQUIRE(damageRolls.min() == Constants::Damage::IMMUNE);
      REQUIRE(registry.all_of<calc_damage::tags::DefenderImmune>(entity));
    }
    else {
      REQUIRE_FALSE(damageRolls.max() == Constants::Damage::IMMUNE);
      REQUIRE_FALSE(damageRolls.min() == Constants::Damage::IMMUNE);
      REQUIRE_FALSE(registry.all_of<calc_damage::tags::DefenderImmune>(entity));
    }

    REQUIRE_FALSE(registry.all_of<calc_damage::tags::IgnoredStatusMove>(entity));
  });
}

TEST_CASE("Calculate Damage: Vertical Slice 1", "[Simulation][CalculateDamage][SingleBattle][VerticalSlice1]") {
  const IdealDamageValues furyAttackBaseDamage{
    {14U, 13U, 13U, 13U, 13U, 13U, 13U, 13U, 12U, 12U, 12U, 12U, 12U, 12U, 12U, 11U},
    {{{21U, 1U}, {23U, 7U}, {25U, 7U}, {27U, 1U}}},
    12U,
  };

  const IdealDamageValues thunderboltBaseDamage{
    {434U, 428U, 426U, 420U, 416U, 410U, 408U, 402U, 398U, 392U, 390U, 386U, 380U, 378U, 372U, 368U},
    {{{1U, 16U}}},
    401U,
  };

  const IdealDamageValues thunderboltAVDamage{
    {290U, 288U, 284U, 282U, 278U, 276U, 272U, 270U, 266U, 264U, 260U, 258U, 254U, 252U, 248U, 246U},
    {{{1U, 6U}, {2U, 10U}}},
    268U,
  };

  const IdealDamageValues furyAttackCritDamage{
    {21U, 20U, 20U, 20U, 20U, 19U, 19U, 19U, 19U, 19U, 18U, 18U, 18U, 18U, 18U, 17U},
    {{{14U, 1U}, {15U, 4U}, {16U, 5U}, {17U, 5U}, {18U, 1U}}},
    19U,
  };

  const IdealDamageValues thunderboltCritDamage{
    {650U, 642U, 636U, 630U, 624U, 618U, 608U, 602U, 596U, 590U, 584U, 578U, 570U, 564U, 558U, 552U},
    {{{1U, 16U}}},
    601U,
  };

  const IdealDamageValues thunderboltCritAVDamage{
    {434U, 428U, 426U, 420U, 416U, 410U, 408U, 402U, 398U, 392U, 390U, 386U, 380U, 378U, 372U, 368U},
    {{{1U, 16U}}},
    401U,
  };

  const IdealDamageValues thunderboltSpdBoostAVDamage{
    {194U, 192U, 188U, 188U, 186U, 182U, 182U, 180U, 176U, 176U, 174U, 170U, 170U, 168U, 164U, 164U},
    {{{2U, 16U}}},
    179U,
  };
  TestSimulation test{GameMechanics::SCARLET_VIOLET, BattleFormat::SINGLES};

  for (std::size_t i = 0; i < 8U; i++) {
    auto p1Info = test.pokemon(dex::Species::EMPOLEON, Level{99U}, dex::Move::FURY_ATTACK);
    auto p2Info = test.pokemon(dex::Species::AMPHAROS, dex::Nature::MODEST, dex::Move::THUNDERBOLT);

    if (i & 1U) {
      p1Info.item = dex::Item::ASSAULT_VEST;
    }
    else {
      p1Info.item = std::nullopt;
    }

    if (i & 2U) {
      p1Info.currentBoosts.spd = std::nullopt;
    }
    else {
      p1Info.currentBoosts.spd = 1;
    }

    p2Info.nature = dex::Nature::MODEST;
    if (i & 4U) {
      p2Info.item = dex::Item::CHOICE_SPECS;
      p2Info.currentBoosts.spa = std::nullopt;
    }
    else {
      p2Info.item = std::nullopt;
      p2Info.currentBoosts.spa = 1;
    }

    test.setupBattle(
      test.side(p1Info),
      test.side(p2Info),
      CalcDamageInputInfo{Slot::P1A, Slot::P2A, {dex::Move::FURY_ATTACK}},
      CalcDamageInputInfo{Slot::P2A, Slot::P1A, {dex::Move::THUNDERBOLT}});
  }

  auto variableOptions = setOptions(test);
  INFO(variableOptions.values());

  auto& options = test.calcDamageOptions();
  options.setCalculateUpToFoeHp(variableOptions.calculateUpToFoeHp)
    .setNoKoChanceCalculation(!variableOptions.getKoUses)
    .setDamageRollOptions(variableOptions.damageRollOptions);

  auto results = test.calculateDamage();

  const auto damageRolls = results.damageRollResults();
  const auto hpLost = results.hpLostResults();
  const auto hpRecovered = results.hpRecoveredResults();
  const auto koUses = results.usesUntilKoResults();

  auto& battleInfoList = test.battleInfoList;
  REQUIRE(damageRolls.size() == 16U);
  REQUIRE(hpLost.empty());
  REQUIRE(hpRecovered.empty());

  if (options.getNoKoChanceCalculation()) {
    REQUIRE(koUses.empty());
  }
  else {
    std::size_t idealKoUsesSize = 0U;
    if (variableOptions.damageRollOptions.getP1() & ALL_DAMAGE_ROLLS) {
      idealKoUsesSize += battleInfoList.size();
    }
    if (variableOptions.damageRollOptions.getP2() & ALL_DAMAGE_ROLLS) {
      idealKoUsesSize += battleInfoList.size();
    }
    REQUIRE(koUses.size() == idealKoUsesSize);
  }

  auto pickIdealDamageValues = [&](
                                 dex::Move move,
                                 DamageRollKind damageRollKind,
                                 bool targetHasAssaultVest,
                                 bool targetHasSpdBoost) -> const IdealDamageValues& {
    REQUIRE((move == dex::Move::FURY_ATTACK || move == dex::Move::THUNDERBOLT));
    bool isCrit = isDamageKindCrit(damageRollKind);

    if (move == dex::Move::FURY_ATTACK) {
      return isCrit ? furyAttackCritDamage : furyAttackBaseDamage;
    }

    if (isCrit) {
      return targetHasAssaultVest ? thunderboltCritAVDamage : thunderboltCritDamage;
    }
    if (targetHasSpdBoost) {
      return targetHasAssaultVest ? thunderboltSpdBoostAVDamage : thunderboltAVDamage;
    }
    return targetHasAssaultVest ? thunderboltAVDamage : thunderboltBaseDamage;
  };

  const types::registry& registry = test.registry();
  damageRolls.each([&](types::entity entity, const DamageRolls& trueDamageRolls) {
    types::entity source = registry.get<CurrentActionSource>(entity).val;
    types::entity target = registry.get<CurrentActionTarget>(entity).val;
    types::stat targetHp = registry.get<stat::CurrentHp>(target).val;
    dex::Move move = registry.get<MoveName>(entity).val;

    PlayerSideId sideId = registry.get<PlayerSide>(registry.get<Side>(target).val).val;
    DamageRollKind damageRollKind = sideId == PlayerSideId::P1 ? variableOptions.damageRollOptions.getP1()
                                                               : variableOptions.damageRollOptions.getP2();

    bool sourceHasChoiceSpecs = registry.all_of<dex::ChoiceSpecs>(source);
    bool sourceHasSpaBoost = registry.all_of<SpaBoost>(source);
    bool targetHasAssaultVest = registry.all_of<dex::AssaultVest>(target);
    bool targetHasSpdBoost = registry.all_of<SpdBoost>(target);

    CAPTURE(move, damageRollKind, sourceHasChoiceSpecs, sourceHasSpaBoost, targetHasAssaultVest, targetHasSpdBoost);

    const IdealDamageValues& idealDamageValues =
      pickIdealDamageValues(move, damageRollKind, targetHasAssaultVest, targetHasSpdBoost);
    checkVerticalSliceDamageRolls(trueDamageRolls, idealDamageValues, variableOptions, damageRollKind, targetHp);

    if (damageRollKind & DamageRollKind::ALL_DAMAGE_ROLLS && variableOptions.getKoUses) {
      REQUIRE(koUses.contains(entity));
      const auto [trueKosUses] = koUses.get(entity);
      checkVerticalSliceKoUses(trueKosUses, idealDamageValues);
    }
  });
}

TEST_CASE("Calculate Damage: Vertical Slice 2", "[Simulation][CalculateDamage][DoubleBattle][VerticalSlice2]") {
  static constexpr types::stat BRAVIARY_MAX_HP = 310U;
  struct IdealDamageValuesPairs {
    IdealDamageValues baseDamage;
    IdealDamageValues critDamage;

    const IdealDamageValues& pickValues(DamageRollKind damageRollKind) const {
      return isDamageKindCrit(damageRollKind) ? critDamage : baseDamage;
    }
  };

  struct IdealFlashCannonDamage {
   private:
    IdealDamageValuesPairs metronome0FullHp;
    IdealDamageValuesPairs metronome2FullHp;
    IdealDamageValuesPairs metronome10FullHp;

    IdealDamageValuesPairs metronome0LessHp;
    IdealDamageValuesPairs metronome2LessHp;

   public:
    IdealFlashCannonDamage(
      const IdealDamageValuesPairs& metronome0, const IdealDamageValuesPairs& metronome2,
      const IdealDamageValuesPairs& metronome10, const calc_damage::UsesUntilKo& reducedHpHits)
        : metronome0FullHp(metronome0),
          metronome2FullHp(metronome2),
          metronome10FullHp(metronome10),
          metronome0LessHp(metronome0),
          metronome2LessHp(metronome2) {
      metronome0LessHp.baseDamage.koUses = metronome0LessHp.critDamage.koUses = metronome2LessHp.baseDamage.koUses =
        reducedHpHits;
    }

    const IdealDamageValues& pickValues(
      const dex::MetronomeItem::Effect* metronomeEffect, types::stat braviaryHp, DamageRollKind damageRollKind) const {
      if (!metronomeEffect) {
        return braviaryHp == BRAVIARY_MAX_HP ? metronome0FullHp.pickValues(damageRollKind)
                                             : metronome0LessHp.pickValues(damageRollKind);
      }
      if (metronomeEffect->successiveHits == 2U) {
        return braviaryHp == BRAVIARY_MAX_HP ? metronome2FullHp.pickValues(damageRollKind)
                                             : metronome2LessHp.pickValues(damageRollKind);
      }
      REQUIRE(metronomeEffect->successiveHits == 10U);
      return metronome10FullHp.pickValues(damageRollKind);
    }
  };

  struct IdealReversalDamage {
   private:
    struct ReflectBasedDamage {
      IdealDamageValues withReflect;
      IdealDamageValuesPairs withoutReflect;

      const IdealDamageValues& pickValues(bool reflect, DamageRollKind damageRollKind) const {
        if (reflect && !isDamageKindCrit(damageRollKind)) {
          return withReflect;
        }
        return withoutReflect.pickValues(damageRollKind);
      }
    };

   public:
    ReflectBasedDamage bp20;
    ReflectBasedDamage bp40;
    ReflectBasedDamage bp150;

    const IdealDamageValues& pickValues(types::stat braviaryHp, bool reflect, DamageRollKind damageRollKind) const {
      if (braviaryHp == BRAVIARY_MAX_HP) {
        return bp20.pickValues(reflect, damageRollKind);
      }
      if (braviaryHp == BRAVIARY_MAX_HP * 0.5F) {
        return bp40.pickValues(reflect, damageRollKind);
      }
      return bp150.pickValues(reflect, damageRollKind);
    }
  };

  const IdealFlashCannonDamage idealFlashCannonDamage{
    {
      {
        {187U, 184U, 183U, 181U, 180U, 177U, 175U, 174U, 172U, 169U, 168U, 166U, 165U, 162U, 160U, 159U},
        {{{2U, 16U}}},
        172U,
      },
      {
        {280U, 277U, 274U, 271U, 268U, 265U, 262U, 259U, 258U, 255U, 252U, 249U, 246U, 243U, 240U, 237U},
        {{{2U, 16U}}},
        259U,
      },
    },

    {
      {
        {262U, 258U, 256U, 253U, 252U, 248U, 245U, 244U, 241U, 237U, 235U, 232U, 231U, 227U, 224U, 223U},
        {{{2U, 16U}}},
        242U,
      },
      {
        {392U, 388U, 384U, 379U, 375U, 371U, 367U, 363U, 361U, 357U, 353U, 349U, 344U, 340U, 336U, 332U},
        {{{1U, 16U}}},
        362U,
      },
    },

    {
      {
        {374U, 368U, 366U, 362U, 360U, 354U, 350U, 348U, 344U, 338U, 336U, 332U, 330U, 324U, 320U, 318U},
        {{{1U, 16U}}},
        345U,
      },
      {
        {560U, 554U, 548U, 542U, 536U, 530U, 524U, 518U, 516U, 510U, 504U, 498U, 492U, 486U, 480U, 474U},
        {{{1U, 16U}}},
        518U,
      },
    },
    {{{1U, 16U}}}};

  const IdealReversalDamage idealReversalDamage{
    {
      {
        {22U, 21U, 21U, 21U, 21U, 21U, 21U, 20U, 20U, 20U, 19U, 19U, 19U, 19U, 19U, 19U},
        {{{14U, 1U}, {15U, 9U}, {16U, 6U}}},
        20U,
      },
      {
        {
          {33U, 32U, 32U, 32U, 31U, 31U, 31U, 30U, 30U, 30U, 29U, 29U, 29U, 28U, 28U, 28U},
          {{{10U, 10U}, {11U, 6U}}},
          30U,
        },
        {
          {49U, 48U, 48U, 47U, 47U, 46U, 46U, 45U, 45U, 44U, 44U, 43U, 43U, 42U, 42U, 41U},
          {{{7U, 13U}, {8U, 3U}}},
          45U,
        },
      },
    },

    {
      {
        {43U, 42U, 41U, 41U, 41U, 40U, 40U, 39U, 39U, 39U, 38U, 37U, 37U, 37U, 37U, 36U},
        {{{7U, 1U}, {8U, 10U}, {9U, 5U}}},
        39U,
      },
      {
        {
          {64U, 63U, 62U, 62U, 61U, 60U, 60U, 59U, 58U, 58U, 57U, 56U, 56U, 55U, 55U, 54U},
          {{{5U, 7U}, {6U, 9U}}},
          59U,
        },
        {
          {96U, 95U, 94U, 93U, 92U, 91U, 90U, 89U, 88U, 87U, 86U, 85U, 84U, 83U, 82U, 81U},
          {{{4U, 16U}}},
          88U,
        },
      },
    },

    {
      {
        {157U, 155U, 154U, 152U, 151U, 149U, 147U, 146U, 145U, 143U, 141U, 140U, 138U, 137U, 135U, 133U},
        {{{2U, 5U}, {3U, 11U}}},
        145U,
      },
      {
        {
          {236U, 233U, 231U, 228U, 226U, 224U, 221U, 219U, 217U, 214U, 212U, 210U, 207U, 205U, 202U, 200U},
          {{{2U, 16U}}},
          218U,
        },
        {
          {354U, 350U, 346U, 343U, 339U, 336U, 332U, 329U, 325U, 322U, 318U, 315U, 311U, 307U, 304U, 300U},
          {{{1U, 16U}}},
          327U,
        },
      },
    },
  };

  TestSimulation test{GameMechanics::SCARLET_VIOLET, BattleFormat::DOUBLES};

  for (std::size_t i = 0; i < 18U; i++) {
    bool useReflect = i % 2U == 1U;
    std::size_t metronomeStage = (i / 2U) % 3U;
    std::size_t reversalStage = (i / 6U) % 3U;
    auto p1AInfo = test.pokemon(dex::Species::BRAVIARY, dex::Ability::DEFIANT, dex::Gender::MALE, dex::Move::REVERSAL);
    auto p2AInfo = test.pokemon(
      dex::Species::BLADE_AEGISLASH,
      dex::Ability::STANCE_CHANGE,
      dex::Gender::FEMALE,
      dex::Item::METRONOME,
      dex::Move::FLASH_CANNON);

    switch (metronomeStage) {
      case 1U: {
        p2AInfo.effectData.metronome = {2U, dex::Move::FLASH_CANNON};
        break;
      }
      case 2U: {
        p2AInfo.effectData.metronome = {10U, dex::Move::FLASH_CANNON};
        break;
      }
      default: break;
    }

    switch (reversalStage) {
      case 1U: {
        p1AInfo.currentHp = (types::stat)(BRAVIARY_MAX_HP * 0.5F);
        break;
      }
      case 2U: {
        p1AInfo.currentHp = (types::stat)(BRAVIARY_MAX_HP * 0.1F);
        break;
      }
      default: break;
    }

    auto p1Side = test.side(
      p1AInfo,
      test.pokemon(
        dex::Species::CLAYDOL,
        dex::Ability::LEVITATE,
        dex::Item::LUM_BERRY,
        dex::Status::TOX,
        dex::BadPoison::Effect{3U},
        dex::Move::ALLY_SWITCH));
    auto p2Side = test.side(
      p2AInfo,
      test.pokemon(
        dex::Species::GRIMMSNARL,
        dex::Ability::PRANKSTER,
        dex::Gender::MALE,
        dex::Item::MIRROR_HERB,
        dex::Move::REFLECT));

    if (useReflect) {
      p2Side.reflect = 1U;
    }

    test.setupBattle(
      p1Side,
      p2Side,
      CalcDamageInputInfo{Slot::P1A, Slot::P2B, {dex::Move::REVERSAL}},
      CalcDamageInputInfo{Slot::P2A, Slot::P1A, {dex::Move::FLASH_CANNON}});
  }

  auto variableOptions = setOptions(test);
  INFO(variableOptions.values());

  auto& options = test.calcDamageOptions();
  options.setCalculateUpToFoeHp(variableOptions.calculateUpToFoeHp)
    .setNoKoChanceCalculation(!variableOptions.getKoUses)
    .setDamageRollOptions(variableOptions.damageRollOptions);

  auto results = test.calculateDamage();

  const auto damageRolls = results.damageRollResults();
  const auto hpLost = results.hpLostResults();
  const auto hpRecovered = results.hpRecoveredResults();
  const auto koUses = results.usesUntilKoResults();

  auto& battleInfoList = test.battleInfoList;
  REQUIRE(damageRolls.size() == 36U);
  REQUIRE(hpLost.empty());
  REQUIRE(hpRecovered.empty());

  if (options.getNoKoChanceCalculation()) {
    REQUIRE(koUses.empty());
  }
  else {
    std::size_t idealKoUsesSize = 0U;
    if (variableOptions.damageRollOptions.getP1() & ALL_DAMAGE_ROLLS) {
      idealKoUsesSize += battleInfoList.size();
    }
    if (variableOptions.damageRollOptions.getP2() & ALL_DAMAGE_ROLLS) {
      idealKoUsesSize += battleInfoList.size();
    }
    REQUIRE(koUses.size() == idealKoUsesSize);
  }

  const types::registry& registry = test.registry();
  damageRolls.each([&](types::entity entity, const DamageRolls& trueDamageRolls) {
    types::entity source = registry.get<CurrentActionSource>(entity).val;
    types::entity target = registry.get<CurrentActionTarget>(entity).val;
    types::stat sourceHp = registry.get<stat::CurrentHp>(source).val;
    types::stat targetHp = registry.get<stat::CurrentHp>(target).val;
    dex::Move move = registry.get<MoveName>(entity).val;
    REQUIRE((move == dex::Move::FLASH_CANNON || move == dex::Move::REVERSAL));

    Side targetSide = registry.get<Side>(target);
    PlayerSideId sideId = registry.get<PlayerSide>(targetSide.val).val;
    DamageRollKind damageRollKind = sideId == PlayerSideId::P1 ? variableOptions.damageRollOptions.getP1()
                                                               : variableOptions.damageRollOptions.getP2();

    bool reflect = registry.all_of<dex::Reflect::Effect>(targetSide.val);
    const dex::MetronomeItem::Effect* metronomeEffect = registry.try_get<dex::MetronomeItem::Effect>(source);

    CAPTURE(move, damageRollKind, reflect, sourceHp, targetHp, metronomeEffect ? metronomeEffect->successiveHits : 0U);

    const IdealDamageValues& idealDamageValues =
      move == dex::Move::FLASH_CANNON ? idealFlashCannonDamage.pickValues(metronomeEffect, targetHp, damageRollKind)
                                      : idealReversalDamage.pickValues(sourceHp, reflect, damageRollKind);
    checkVerticalSliceDamageRolls(trueDamageRolls, idealDamageValues, variableOptions, damageRollKind, targetHp);

    if (damageRollKind & DamageRollKind::ALL_DAMAGE_ROLLS && variableOptions.getKoUses) {
      REQUIRE(koUses.contains(entity));
      const auto [trueKosUses] = koUses.get(entity);
      checkVerticalSliceKoUses(trueKosUses, idealDamageValues);
    }
  });
}
}  // namespace pokesim
