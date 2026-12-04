#include "Benchmarks.hpp"

namespace pokesim {
namespace {
struct Random {
 private:
  inline static std::vector<dex::Move> availableAttackingMoves{};
  inline static std::vector<dex::Ability> availableAbilities{};

  template <typename T>
  static auto pickFromList(const T& list, types::rngState& rngState) {
    return list.at(internal::nextBoundedRandomValue(rngState, (types::rngResult)list.size()));
  }

  template <typename MinMaxStruct>
  static auto pickFromBounds(types::rngState& rngState) {
    return internal::nextBoundedRandomValue(rngState, MinMaxStruct::MAX + 1U, MinMaxStruct::MIN);
  }

  template <typename Move>
  struct IsAttacking {
    static constexpr bool run() { return Move::category(GameMechanics::LATEST) != dex::MoveCategory::STATUS; }
  };

  template <typename Species>
  struct RequiredAbility {
    template <typename, typename = void>
    struct hasRequiredAbility : std::false_type {};
    template <typename T>
    struct hasRequiredAbility<T, std::void_t<decltype(T::requiredAbility)>> : std::true_type {};

    static constexpr dex::Ability run() {
      dex::Ability ability = dex::Ability::NO_ABILITY;
      if constexpr (hasRequiredAbility<Species>::value) {
        ability = Species::requiredAbility(GameMechanics::LATEST);
      }
      return ability;
    }
  };

  template <typename Ability>
  struct HasRequiredSpecies {
    template <typename, typename = void>
    struct hasRequiredSpecies : std::false_type {};
    template <typename T>
    struct hasRequiredSpecies<T, std::void_t<typename T::requiredForms>> : std::true_type {};

    static constexpr bool run() { return hasRequiredSpecies<Ability>::value; }
  };

  static dex::Species pickSpecies(types::rngState& rngState, const Pokedex& pokedex) {
    dex::Species item = Benchmark::getCurrentSpecies();
    if (item == dex::Species::NO_SPECIES) {
      item = pickFromList(pokedex.getStaticValue<Pokedex::supportedSpecies>(), rngState);
    }

    return item;
  }

  static dex::Item pickItem(types::rngState& rngState, const Pokedex& pokedex) {
    dex::Item item = Benchmark::getCurrentItem();
    if (item == dex::Item::NO_ITEM) {
      item = pickFromList(pokedex.getStaticValue<Pokedex::supportedItems>(), rngState);
    }

    return item;
  }

  static void setAttackingMoves(const Pokedex& pokedex) {
    if (!availableAttackingMoves.empty()) return;

    for (dex::Move move : pokedex.getStaticValue<Pokedex::supportedMoves>()) {
      if (dex::enumToTag<IsAttacking>(move)) {
        availableAttackingMoves.push_back(move);
      }
    }
  }

  static std::vector<dex::Move> pickUniqueMoveList(
    types::rngState& rngState, const Pokedex& pokedex, bool attackingMovesOnly) {
    if (Benchmark::getCurrentMove() != dex::Move::NO_MOVE) {
      return {Benchmark::getCurrentMove()};
    }

    std::vector<dex::Move> movesPicked{Constants::MoveSlots::MAX};
    std::vector<dex::Move> unusedMoves;
    if (attackingMovesOnly) {
      setAttackingMoves(pokedex);
      unusedMoves.assign(availableAttackingMoves.begin(), availableAttackingMoves.end());
    }
    else {
      auto supportedMoves = pokedex.getStaticValue<Pokedex::supportedMoves>();
      unusedMoves.assign(supportedMoves.begin(), supportedMoves.end());
    }

    for (std::size_t i = 0; i < movesPicked.size(); i++) {
      dex::Move move =
        unusedMoves[internal::nextBoundedRandomValue(rngState, (types::rngResult)(unusedMoves.size() - i))];
      movesPicked[i] = move;
      auto end = std::remove(unusedMoves.begin(), unusedMoves.end(), move);
      (void)end;
    }

    return movesPicked;
  }

  static dex::Ability pickAbility(types::rngState& rngState, dex::Species& species, const Pokedex& pokedex) {
    dex::Ability ability = Benchmark::getCurrentAbility();
    if (ability != dex::Ability::NO_ABILITY) {
      return ability;
    }

    if (availableAbilities.empty()) {
      for (dex::Ability supportedAbility : pokedex.getStaticValue<Pokedex::supportedAbilities>()) {
        if (!dex::enumToTag<HasRequiredSpecies>(supportedAbility)) {
          availableAbilities.push_back(supportedAbility);
        }
      }
    }

    ability = dex::enumToTag<RequiredAbility>(species);
    if (ability == dex::Ability::NO_ABILITY) {
      return pickFromList(availableAbilities, rngState);
    }

    return ability;
  }

  static PokemonCreationInfo createRandomPokemon(types::rngState& rngState, Pokedex& pokedex) {
    PokemonCreationInfo info;
    info.species = pickSpecies(rngState, pokedex);
    info.level = pickFromBounds<Constants::PokemonLevel>(rngState);
    info.item = pickItem(rngState, pokedex);
    info.ability = pickAbility(rngState, info.species, pokedex);

    info.gender = (dex::Gender)internal::nextBoundedRandomValue(rngState, dex::TOTAL_GENDER_COUNT);
    info.nature = (dex::Nature)internal::nextBoundedRandomValue(rngState, dex::TOTAL_NATURE_COUNT + 1U);

    info.evs.hp = pickFromBounds<Constants::PokemonEv>(rngState);
    info.evs.atk = pickFromBounds<Constants::PokemonEv>(rngState);
    info.evs.def = pickFromBounds<Constants::PokemonEv>(rngState);
    info.evs.spa = pickFromBounds<Constants::PokemonEv>(rngState);
    info.evs.spd = pickFromBounds<Constants::PokemonEv>(rngState);
    info.evs.spe = pickFromBounds<Constants::PokemonEv>(rngState);

    info.ivs.hp = pickFromBounds<Constants::PokemonIv>(rngState);
    info.ivs.atk = pickFromBounds<Constants::PokemonIv>(rngState);
    info.ivs.def = pickFromBounds<Constants::PokemonIv>(rngState);
    info.ivs.spa = pickFromBounds<Constants::PokemonIv>(rngState);
    info.ivs.spd = pickFromBounds<Constants::PokemonIv>(rngState);
    info.ivs.spe = pickFromBounds<Constants::PokemonIv>(rngState);

    auto moves = pickUniqueMoveList(rngState, pokedex, false);
    for (dex::Move move : moves) {
      info.moves.push_back({move});
    }

    entt::dense_set<dex::Species> species;
    species.insert(info.species);
    pokedex.loadSpecies(species);

    info.currentHp = internal::nextBoundedRandomValue(
      rngState,
      computeStatFromBaseStat(
        dex::Stat::HP,
        pokedex.getSpeciesData<BaseStats>(info.species),
        info.level.value(),
        info.nature.value(),
        {info.evs.hp.value()},
        {info.ivs.hp.value()}),
      Constants::PokemonCurrentHpStat::MIN + 1U);

    info.status = (dex::Status)internal::nextBoundedRandomValue(rngState, dex::TOTAL_STATUS_COUNT + 1U);

    return info;
  }

  static SideCreationInfo createRandomSide(types::rngState& rngState, Pokedex& pokedex) {
    SideCreationInfo side;
    for (types::teamPositionIndex i = 0U; i < Constants::TeamSize::MAX; i++) {
      side.team.emplace_back(createRandomPokemon(rngState, pokedex));
    }
    return side;
  }

  static BattleCreationInfo createRandomBattle(types::rngState& rngState, Pokedex& pokedex) {
    BattleCreationInfo battle;

    battle.sides = {
      createRandomSide(rngState, pokedex),
      createRandomSide(rngState, pokedex),
    };

    battle.turn = (pickFromBounds<Constants::TurnCount>(rngState) / 2U) + 1U;
    battle.rngSeed = rngState;
    battle.probability =
      pickFromBounds<Constants::PercentChance>(rngState) / (types::probability)Constants::PercentChance::MAX;

    return battle;
  }

  static MoveDecision createMoveDecision(
    types::rngState& rngState, const PokemonCreationInfo& pokemon, Slot pokemonSlot, const Simulation& simulation) {
    MoveDecision decision{pokemonSlot};

    if (simulation.isBattleFormat(BattleFormat::SINGLES)) {
      decision.targetSlot = pokemonSlot == Slot::P1A ? Slot::P2A : Slot::P1A;
    }
    else {
      std::vector<Slot> targetOptions{Slot::P1A, Slot::P2A, Slot::P1B, Slot::P2B};

      auto end = std::remove(targetOptions.begin(), targetOptions.begin(), pokemonSlot);
      (void)end;
      targetOptions.pop_back();
      decision.targetSlot = pickFromList(targetOptions, rngState);
    }

    decision.move = pickFromList(pokemon.moves, rngState).name;
    return decision;
  }

  static SwitchDecision createSwitchDecision(
    types::rngState& rngState, Slot pokemonSlot, const Simulation& simulation) {
    SwitchDecision decision{pokemonSlot};
    bool isP1 = slotToSideId(pokemonSlot) == PlayerSideId::P1;
    std::vector<Slot> targetOptions = isP1 ? std::vector{Slot::P1C, Slot::P1D, Slot::P1E, Slot::P1F}
                                           : std::vector{Slot::P2C, Slot::P2D, Slot::P2E, Slot::P2F};

    if (simulation.isBattleFormat(BattleFormat::SINGLES)) {
      targetOptions.push_back(isP1 ? Slot::P1B : Slot::P2B);
    }

    decision.targetSlot = pickFromList(targetOptions, rngState);

    return decision;
  }

  static types::slotDecision createSlotDecision(
    types::rngState& rngState, const PokemonCreationInfo& pokemon, Slot pokemonSlot, const Simulation& simulation) {
    // Generally, moves are used twice as often as pokemon are switched out in a game.
    if (internal::nextBoundedRandomValue(rngState, 3U) == 0U) {
      return createSwitchDecision(rngState, pokemonSlot, simulation);
    }
    return createMoveDecision(rngState, pokemon, pokemonSlot, simulation);
  }

  static TurnDecisionInfo createRandomTurnDecision(
    types::rngState& rngState, const BattleCreationInfo& battle, const Simulation& simulation) {
    SideDecision p1Decision{PlayerSideId::P1};
    SideDecision p2Decision{PlayerSideId::P2};
    if (simulation.isBattleFormat(BattleFormat::SINGLES)) {
      p1Decision.decisions =
        types::slotDecisions{createSlotDecision(rngState, battle.sides.p1().team[0], Slot::P1A, simulation)};
      p2Decision.decisions =
        types::slotDecisions{createSlotDecision(rngState, battle.sides.p2().team[0], Slot::P2A, simulation)};
    }
    else {
      p1Decision.decisions = types::slotDecisions{
        createSlotDecision(rngState, battle.sides.p1().team[0], Slot::P1A, simulation),
        createSlotDecision(rngState, battle.sides.p1().team[1], Slot::P1B, simulation),
      };
      p2Decision.decisions = types::slotDecisions{
        createSlotDecision(rngState, battle.sides.p2().team[0], Slot::P2A, simulation),
        createSlotDecision(rngState, battle.sides.p2().team[1], Slot::P2B, simulation),
      };
    }

    TurnDecisionInfo turnDecision{p1Decision, p2Decision};

    for (auto& sideDecision : turnDecision) {
      for (auto& slotDecision : sideDecision.decisions.get<types::slotDecisions>()) {
        if (!slotDecision.holds<MoveDecision>()) {
          continue;
        }

        if (simulation.pokedex().moveHasAll<move::tags::Self>(slotDecision.get<MoveDecision>().move)) {
          slotDecision.get<MoveDecision>().targetSlot = slotDecision.sourceSlot();
        }
      }
    }

    return turnDecision;
  }

  static CalcDamageInputInfo createRandomCalcDamageInput(types::rngState& rngState, const Pokedex& pokedex) {
    CalcDamageInputInfo inputInfo{
      pickFromList(internal::VALID_SLOTS, rngState),
      pickFromList(internal::VALID_SLOTS, rngState),
    };

    inputInfo.moves = pickUniqueMoveList(rngState, pokedex, true);

    return inputInfo;
  }

  static AnalyzeEffectInputInfo createRandomAnalyzeEffectInput(types::rngState& rngState, const Pokedex& pokedex) {
    AnalyzeEffectInputInfo inputInfo{
      pickFromList(internal::VALID_SLOTS, rngState),
      pickFromList(internal::VALID_SLOTS, rngState),
    };

    inputInfo.effectTarget =
      internal::nextBoundedRandomValue(rngState, 2U) == 0U ? inputInfo.attackerSlot : inputInfo.defenderSlot;

    types::boost boost = (types::boost)internal::nextBoundedRandomValue(
      rngState,
      (types::rngResult)(Constants::PokemonStatBoost::MAX - Constants::PokemonStatBoost::MIN + 1U));
    boost += Constants::PokemonStatBoost::MIN;

    inputInfo.boostEffect = {{
      (dex::Stat)(1 << internal::nextBoundedRandomValue(rngState, dex::TOTAL_STAT_COUNT, 1U)),
      boost,
    }};

    inputInfo.moves = pickUniqueMoveList(rngState, pokedex, true);

    return inputInfo;
  }

  template <typename SimulationTag, bool oneRandomBattle, bool oneRandomInput>
  struct Assign : BenchmarkInputHolder {
   private:
    static constexpr auto getFirstTag() {
      if constexpr (std::is_same_v<SimulationTag, tags::SimulateTurn>) {
        return "SimulateTurn";
      }
      else if constexpr (std::is_same_v<SimulationTag, tags::CalculateDamage>) {
        return "CalculateDamage";
      }
      else {
        return "AnalyzeEffect";
      }
    }

    static auto& getInputList(BattleCreationInfo& battleCreationInfo) {
      if constexpr (std::is_same_v<SimulationTag, tags::SimulateTurn>) {
        battleCreationInfo.runWithSimulateTurn = true;
        return battleCreationInfo.decisionsToSimulate;
      }
      else if constexpr (std::is_same_v<SimulationTag, tags::CalculateDamage>) {
        battleCreationInfo.runWithCalculateDamage = true;
        return battleCreationInfo.damageCalculations;
      }
      else {
        battleCreationInfo.runWithAnalyzeEffect = true;
        return battleCreationInfo.effectsToAnalyze;
      }
    }

    static auto getRandomInput(
      types::rngState& rngState, const BattleCreationInfo& battle, const Simulation& simulation) {
      if constexpr (std::is_same_v<SimulationTag, tags::SimulateTurn>) {
        return createRandomTurnDecision(rngState, battle, simulation);
      }
      else if constexpr (std::is_same_v<SimulationTag, tags::CalculateDamage>) {
        return createRandomCalcDamageInput(rngState, simulation.pokedex());
      }
      else {
        return createRandomAnalyzeEffectInput(rngState, simulation.pokedex());
      }
    }

   public:
    inline static const std::vector<std::string> TAGS = {
      getFirstTag(),
      (std::string)Benchmark::RANDOM_INPUTS_TAG,
      oneRandomBattle ? "OneRandomBattle" : "ManyRandomBattles",
      oneRandomInput ? "OneRandomInput" : "ManyRandomInputs",
    };

    static void run(
      types::rngState& rngState, types::entityIndex inputCount, Simulation& simulation, Pokedex& pokedex) {
      static_assert(
        oneRandomBattle || !oneRandomInput,
        "Cannot have many battles and one input as each battle would require a different input.");
      std::vector<BattleCreationInfo> battleInfoList;

      if constexpr (oneRandomBattle) {
        battleInfoList.push_back(createRandomBattle(rngState, pokedex));
        BattleCreationInfo& battle = battleInfoList[0];
        pokedex.loadForBattleInfo(battleInfoList);

        if constexpr (oneRandomInput) {
          getInputList(battle).push_back(getRandomInput(rngState, battle, simulation));
          battleInfoList = {inputCount, battleInfoList[0]};
        }
        else {
          for (types::entityIndex i = 0; i < inputCount; i++) {
            getInputList(battle).push_back(getRandomInput(rngState, battle, simulation));
          }
        }
      }
      else {
        battleInfoList.resize(inputCount);
        for (types::entityIndex i = 0; i < inputCount; i++) {
          battleInfoList[i] = createRandomBattle(rngState, pokedex);
          BattleCreationInfo& battle = battleInfoList[i];

          pokedex.loadForBattleInfo({battle});
          getInputList(battle).push_back(getRandomInput(rngState, battle, simulation));
        }
      }

      pokedex.loadForBattleInfo(battleInfoList);
      simulation.createInitialStates(battleInfoList);
    }
  };

 public:
  struct AssignSimulateTurnOneBattleOneInput : Assign<tags::SimulateTurn, true, true> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 16U;
  };
  struct AssignSimulateTurnOneBattleManyInputs : Assign<tags::SimulateTurn, true, false> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 16U;
  };
  struct AssignSimulateTurnManyBattlesManyInputs : Assign<tags::SimulateTurn, false, false> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 16U;
  };

  struct AssignCalcDamageOneBattleOneInput : Assign<tags::CalculateDamage, true, true> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 16U;
  };
  struct AssignCalcDamageOneBattleManyInputs : Assign<tags::CalculateDamage, true, false> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 16U;
  };
  struct AssignCalcDamageManyBattlesManyInputs : Assign<tags::CalculateDamage, false, false> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 16U;
  };

  struct AssignAnalyzeEffectOneBattleOneInput : Assign<tags::AnalyzeEffect, true, true> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 15U;
  };
  struct AssignAnalyzeEffectOneBattleManyInputs : Assign<tags::AnalyzeEffect, true, false> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 15U;
  };
  struct AssignAnalyzeEffectManyBattlesManyInputs : Assign<tags::AnalyzeEffect, false, false> {
    static constexpr types::entityIndex MAX_INPUTS = 1U << 15U;
  };
};
}  // namespace

BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseMonteCarloOptions, Random::AssignSimulateTurnOneBattleOneInput)
BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseMonteCarloOptions, Random::AssignSimulateTurnOneBattleManyInputs)
BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseMonteCarloOptions, Random::AssignSimulateTurnManyBattlesManyInputs)

BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseCalcDamageOptions, Random::AssignCalcDamageOneBattleOneInput)
BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseCalcDamageOptions, Random::AssignCalcDamageOneBattleManyInputs)
BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseCalcDamageOptions, Random::AssignCalcDamageManyBattlesManyInputs)

BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseAnalyzeEffectOptions, Random::AssignAnalyzeEffectOneBattleOneInput)
BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseAnalyzeEffectOptions,
  Random::AssignAnalyzeEffectOneBattleManyInputs)
BENCHMARK_CASE(
  CreatePokedex, CreateSingleBattleSimulation, ChooseAnalyzeEffectOptions,
  Random::AssignAnalyzeEffectManyBattlesManyInputs)
}  // namespace pokesim
