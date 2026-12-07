#pragma once

#ifdef POKESIM_USE_COMBINED_SOURCE_AND_HEADER_FILES
#include "../extras/PokeSim.hpp"
#else
#include <PokeSim.hpp>
#endif

#include <Catch2/catch_amalgamated.hpp>
#include <iostream>

#ifdef _MSC_VER
// In theory, disabling a warning about conversions is a bad idea. That warning, in theory, should also be triggered
// regardless of whether a value is being assigned to an integer or an optional holding that integer. That second theory
// isn't true, which means making the parameters to BattleCreationInfo optional reveals issues I hadn't previously
// seen. I'm disabling this warning here for now until I decide on a better way to deal with that warning besides
// writing "(std::uint8_t)" everywhere. I wouldn't mind that solution, but BattleCreationInfo is a public API and I
// don't want library users to have to do that a bunch. Maybe a custom class like I did for variant, maybe a literal to
// define an uint8 directly, or maybe something else.
// TODO(aed3): Fix this properly.
#pragma warning(disable : 4244)
#endif

namespace pokesim {
inline std::string createBenchmarkName(const std::initializer_list<std::vector<std::string>>& tagLists) {
  std::string name;
  for (const auto& tags : tagLists) {
    for (const auto& tag : tags) {
      name += tag + "-";
    }
  }

  return name.substr(0, name.size() - 1U);
}

inline std::string createTestCaseTags(const std::initializer_list<std::vector<std::string>>& tagLists) {
  std::string name;
  for (const auto& tags : tagLists) {
    for (const auto& tag : tags) {
      name += "[" + tag + "]";
    }
  }

  return name;
}

struct BenchmarkInputHolder {
  static constexpr types::entityIndex MAX_INPUTS = 1U << 17U;
};

using CreatePokedexFn = Pokedex(types::rngState&);
using CreateSimulationFn = Simulation(types::rngState&, Pokedex&);
using ChooseOptionsFn = void(types::rngState&, Simulation&);
using AssignInputsFn = void(types::rngState&, types::entityIndex, Simulation&, Pokedex&);

struct Benchmark {
  static constexpr std::string_view RANDOM_INPUTS_TAG = "RandomInputs";

  static inline types::entityIndex inputCount = 0U;
  static inline types::rngState rngState = 0U;
  static inline types::rngState sampleRngState = 0U;
  static inline std::size_t sample = 0U;
  static inline int iteration = 0U;

 private:
  static inline std::vector<types::entityIndex> inputCounts;
  static inline std::vector<std::string> items, moves, abilities, species;
  static inline dex::Species currentSpecies;
  static inline dex::Item currentItem;
  static inline dex::Move currentMove;
  static inline dex::Ability currentAbility;

  static void runInputCounts(
    const std::string& name, types::entityIndex maxInputs, CreatePokedexFn createPokedex,
    CreateSimulationFn createSimulation, ChooseOptionsFn chooseOptions, AssignInputsFn assignInputs) {
    for (inputCount = 1; inputCount < maxInputs; inputCount *= 2U) {
      if (!inputCounts.empty() && std::find(inputCounts.begin(), inputCounts.end(), inputCount) == inputCounts.end()) {
        continue;
      }

      rngState = 1U;
      sample = 0U;
      BENCHMARK_ADVANCED(name + " [" + std::to_string(inputCount) + "]")(Catch::Benchmark::Chronometer meter) {
        sample++;
        sampleRngState = rngState;

        Pokedex pokedex = createPokedex(rngState);
        std::vector<Simulation> simulations;
        simulations.reserve(meter.runs());

        types::rngState rngStateAtSimulationCreation = rngState;
        for (int iteration = 0; iteration < meter.runs(); iteration++) {
          rngState = rngStateAtSimulationCreation;
          Simulation& simulation = simulations.emplace_back(createSimulation(rngState, pokedex));
          chooseOptions(rngState, simulation);
          assignInputs(rngState, inputCount, simulation, pokedex);
        }

        meter.measure([&simulations](int measureIteration) {
          Benchmark::iteration = measureIteration;
          simulations[measureIteration].run();
        });
      };
    }
  }

  template <typename Tag>
  struct MatchesName {
    static bool run(const std::string& name) {
      return Tag::Strings::name() == name || Tag::Strings::smogonId() == name;
    }
  };

  template <auto GetSupportedFn, typename Enum>
  static Enum stringToEnum(const std::string& name, const Pokedex& pokedex) {
    Enum selection{};
    for (Enum supportedItem : pokedex.getStaticValue<GetSupportedFn>()) {
      if (dex::enumToTag<MatchesName>(supportedItem, name)) {
        selection = supportedItem;
        break;
      }
    }
    return selection;
  }

 public:
  static void run(
    const std::string& name, types::entityIndex maxInputs, CreatePokedexFn createPokedex,
    CreateSimulationFn createSimulation, ChooseOptionsFn chooseOptions, AssignInputsFn assignInputs) {
    if (!forChosenRandomInput()) {
      runInputCounts(name, maxInputs, createPokedex, createSimulation, chooseOptions, assignInputs);
      return;
    }

    std::sort(species.begin(), species.end());
    std::sort(items.begin(), items.end());
    std::sort(moves.begin(), moves.end());
    std::sort(abilities.begin(), abilities.end());

    Pokedex pokedex = createPokedex(rngState);
    for (const std::string& speciesName : species) {
      currentSpecies = stringToEnum<Pokedex::supportedSpecies, dex::Species>(speciesName, pokedex);
      if (currentSpecies == dex::Species::NO_SPECIES) {
        continue;
      }

      std::cout << "### [" << speciesName << "]\n";
      runInputCounts(name + speciesName, maxInputs, createPokedex, createSimulation, chooseOptions, assignInputs);
    }
    currentSpecies = dex::Species::NO_SPECIES;

    for (const std::string& itemName : items) {
      currentItem = stringToEnum<Pokedex::supportedItems, dex::Item>(itemName, pokedex);
      if (currentItem == dex::Item::NO_ITEM) {
        continue;
      }

      std::cout << "### [" << itemName << "]\n";
      runInputCounts(name + itemName, maxInputs, createPokedex, createSimulation, chooseOptions, assignInputs);
    }
    currentItem = dex::Item::NO_ITEM;

    for (const std::string& moveName : moves) {
      currentMove = stringToEnum<Pokedex::supportedMoves, dex::Move>(moveName, pokedex);
      if (currentMove == dex::Move::NO_MOVE) {
        continue;
      }

      std::cout << "### [" << moveName << "]\n";
      runInputCounts(name + moveName, maxInputs, createPokedex, createSimulation, chooseOptions, assignInputs);
    }
    currentMove = dex::Move::NO_MOVE;

    for (const std::string& abilityName : abilities) {
      currentAbility = stringToEnum<Pokedex::supportedAbilities, dex::Ability>(abilityName, pokedex);
      if (currentAbility == dex::Ability::NO_ABILITY) {
        continue;
      }

      std::cout << "### [" << abilityName << "]\n";
      runInputCounts(name + abilityName, maxInputs, createPokedex, createSimulation, chooseOptions, assignInputs);
    }
    currentAbility = dex::Ability::NO_ABILITY;
  }

  static Catch::Clara::Parser cliOptions() {
    return Catch::Clara::Opt(items, "items")["--item"]("List of items to test individually") |
           Catch::Clara::Opt(moves, "moves")["--move"]("List of moves to test individually") |
           Catch::Clara::Opt(abilities, "abilities")["--ability"]("List of abilities to test individually") |
           Catch::Clara::Opt(species, "species")["--species"]("List of species to test individually") |
           Catch::Clara::Opt(inputCounts, "input counts")["--inputCount"]["--ic"]("Input counts to test");
  }

  static bool forChosenRandomInput() {
    return !items.empty() || !moves.empty() || !abilities.empty() || !species.empty();
  }

  static dex::Species getCurrentSpecies() { return currentSpecies; }
  static dex::Item getCurrentItem() { return currentItem; }
  static dex::Move getCurrentMove() { return currentMove; }
  static dex::Ability getCurrentAbility() { return currentAbility; }
};

struct CreatePokedex : BenchmarkInputHolder {
  inline static const std::vector<std::string> TAGS = {"SV"};
  static Pokedex run(types::rngState&) { return Pokedex{GameMechanics::SCARLET_VIOLET}; }
};

struct CreateSingleBattleSimulation : BenchmarkInputHolder {
  inline static const std::vector<std::string> TAGS = {"SingleBattle"};
  static Simulation run(types::rngState&, Pokedex& pokedex) { return Simulation{pokedex, BattleFormat::SINGLES}; }
};

struct CreateDoubleBattleSimulation : BenchmarkInputHolder {
  inline static const std::vector<std::string> TAGS = {"DoubleBattle"};
  static Simulation run(types::rngState&, Pokedex& pokedex) { return Simulation{pokedex, BattleFormat::DOUBLES}; }
};

struct ChooseMonteCarloOptions : BenchmarkInputHolder {
  inline static const std::vector<std::string> TAGS = {"MonteCarlo"};
  static void run(types::rngState&, Simulation& simulation) {
    auto& options = simulation.simulateTurnOptions;

    options.setApplyChangesToInputBattle(true)
      .setDamageRollsConsidered({DamageRollKind::ALL_DAMAGE_ROLLS})
      .setMakeBranchesOnRandomEvents(false);
  }
};

struct ChooseRandomBranchingOptions : BenchmarkInputHolder {
  inline static const std::vector<std::string> TAGS = {"Branching"};
  static constexpr types::entityIndex MAX_INPUTS = 1U << 14U;
  static void run(types::rngState&, Simulation& simulation) {
    simulation.simulateTurnOptions.setApplyChangesToInputBattle(true)
      .setDamageRollsConsidered({DamageRollKind::AVERAGE_DAMAGE})
      .setMakeBranchesOnRandomEvents(true);
  }
};

struct ChooseCalcDamageOptions : BenchmarkInputHolder {
  inline static const std::vector<std::string> TAGS = {};
  static void run(types::rngState&, Simulation& simulation) {
    simulation.calculateDamageOptions.setCalculateUpToFoeHp(true).setNoKoChanceCalculation(false).setDamageRollOptions(
      {DamageRollKind::ALL_DAMAGE_ROLLS});
  }
};

struct ChooseAnalyzeEffectOptions : BenchmarkInputHolder {
  inline static const std::vector<std::string> TAGS = {};
  static constexpr types::entityIndex MAX_INPUTS = 1U << 15U;
  static void run(types::rngState&, Simulation& simulation) {
    simulation.analyzeEffectOptions.setCalculateUpToFoeHp(true)
      .setNoKoChanceCalculation(false)
      .setReconsiderActiveEffects(true)
      .setDamageRollOptions({DamageRollKind::ALL_DAMAGE_ROLLS});
  }
};

#define BENCHMARK_CASE(CreatePokedex, CreateSimulation, ChooseOptions, AssignInputs)                                   \
  TEST_CASE(                                                                                                           \
    createBenchmarkName({CreatePokedex::TAGS, CreateSimulation::TAGS, ChooseOptions::TAGS, AssignInputs::TAGS}),       \
    createTestCaseTags({CreatePokedex::TAGS, CreateSimulation::TAGS, ChooseOptions::TAGS, AssignInputs::TAGS})) {      \
    std::string benchmarkName =                                                                                        \
      createBenchmarkName({CreatePokedex::TAGS, CreateSimulation::TAGS, ChooseOptions::TAGS, AssignInputs::TAGS});     \
    types::entityIndex maxInputs = std::min(                                                                           \
      {CreatePokedex::MAX_INPUTS, CreateSimulation::MAX_INPUTS, ChooseOptions::MAX_INPUTS, AssignInputs::MAX_INPUTS}); \
    Benchmark::run(                                                                                                    \
      benchmarkName,                                                                                                   \
      maxInputs,                                                                                                       \
      CreatePokedex::run,                                                                                              \
      CreateSimulation::run,                                                                                           \
      ChooseOptions::run,                                                                                              \
      AssignInputs::run);                                                                                              \
  }
}  // namespace pokesim

class BenchmarkReporter : public Catch::StreamingReporterBase {
  static inline const std::vector<std::string> TABLE_HEADER = {
    "Inputs",
    "Samples",
    "Iterations / Sample",
    "Estimated Completion Time",
    "Mean of Samples",
    "Standard Deviation",
    "Mean / Input Count",
    "Mean Lower Bound / Input Count",
    "Mean Upper Bound / Input Count",
  };
  static inline const std::size_t COLUMN_COUNT = BenchmarkReporter::TABLE_HEADER.size();

  std::size_t currentCell = 0U;
  std::vector<std::pair<std::string, std::string>> failedBenchmarks;

  void addCells(const std::vector<std::string>& cells) {
    for (std::string cell : cells) {
      int cellSizeDiff = (int)(TABLE_HEADER[currentCell].size() - cell.size());
      if (cellSizeDiff > 0) {
        cell.append(cellSizeDiff, ' ');
      }
      m_stream << "| " << cell << " ";
      currentCell++;
      if (currentCell == COLUMN_COUNT) {
        nextTableLine();
      }
    }
  }

  void nextTableLine() {
    if (currentCell) {
      m_stream << "|\n";
      currentCell = 0;
    }
  }

  void flush() { m_stream.flush(); }

  static std::string nanosecondsToString(double nanoseconds) {
    double value = nanoseconds;
    std::string units = "ns";
    if (nanoseconds >= 1e6) {
      value = nanoseconds / 1e6;
      units = "ms";
    }
    else if (nanoseconds >= 1e3) {
      value = nanoseconds / 1e3;
      units = "us";
    }

    std::stringstream stream;
    stream << std::fixed << value << units;
    return stream.str();
  }

 public:
  BenchmarkReporter(Catch::ReporterConfig&& config) : Catch::StreamingReporterBase(std::move(config)) {}

  static std::string getDescription() { return "Reporter for showing benchmark results in a markdown format."; }

  void testCaseStarting(const Catch::TestCaseInfo& info) override {
    Catch::StreamingReporterBase::testCaseStarting(info);
    m_stream << "## " << info.name << "\n";
    addCells(BenchmarkReporter::TABLE_HEADER);
    addCells(std::vector<std::string>{BenchmarkReporter::COLUMN_COUNT, "---"});
    flush();
  }

  void testCaseEnded(const Catch::TestCaseStats& stats) override {
    Catch::StreamingReporterBase::testCaseEnded(stats);
    if (!failedBenchmarks.empty()) {
      m_stream << "\n### Failed Benchmarks:\n";
      for (auto& [inputSize, error] : failedBenchmarks) {
        m_stream << "- Input Size " << inputSize << ": " << error << "\n";
      }
      failedBenchmarks.clear();
    }
    m_stream << "\n\n";
  }

  void benchmarkPreparing(Catch::StringRef name) override {
    Catch::StreamingReporterBase::benchmarkPreparing(name);
    addCells({std::to_string(pokesim::Benchmark::inputCount)});
    flush();
  }

  void benchmarkStarting(const Catch::BenchmarkInfo& info) override {
    Catch::StreamingReporterBase::benchmarkStarting(info);
    addCells({
      std::to_string(info.samples),
      std::to_string(info.iterations),
      nanosecondsToString(info.estimatedDuration),
    });
    flush();
  }

  void benchmarkFailed(Catch::StringRef error) override {
    failedBenchmarks.push_back({std::to_string(pokesim::Benchmark::inputCount), error.data()});
    nextTableLine();
  }

  void benchmarkEnded(const Catch::BenchmarkStats<>& stats) override {
    Catch::StreamingReporterBase::benchmarkEnded(stats);
    auto inputSize = pokesim::Benchmark::inputCount;
    const auto& mean = stats.mean;
    addCells({
      nanosecondsToString(mean.point.count()),
      nanosecondsToString(stats.standardDeviation.point.count()),
      nanosecondsToString(mean.point.count() / inputSize),
      nanosecondsToString(mean.lower_bound.count() / inputSize),
      nanosecondsToString(mean.upper_bound.count() / inputSize),
    });
    nextTableLine();
    flush();
  }

  void testRunStarting(const Catch::TestRunInfo& testRunInfo) override {
    Catch::StreamingReporterBase::testRunStarting(testRunInfo);
    if (m_config->testSpec().hasFilters()) {
      m_stream << m_colour->guardColour(Catch::Colour::BrightYellow) << "Filters: " << m_config->testSpec() << '\n';
    }
    flush();
  }

  void assertionEnded(const Catch::AssertionStats& stats) override {
    const Catch::AssertionResult& result = stats.assertionResult;
    Catch::ResultWas::OfType resultType = result.getResultType();

    if (result.isOk() && resultType != Catch::ResultWas::Warning) {
      return;
    }

    nextTableLine();

    m_stream << "\n### Assertion ";
    switch (resultType) {
      case Catch::ResultWas::ThrewException: {
        m_stream << "Threw an Exception";
        break;
      }
      case Catch::ResultWas::FatalErrorCondition: {
        m_stream << "Fatally Failed";
        break;
      }
      case Catch::ResultWas::Warning: {
        m_stream << "Warned";
        break;
      }
      case Catch::ResultWas::ExplicitFailure: {
        m_stream << "Failed Intentionally";
        break;
      }
      default: {
        m_stream << "Failed";
        break;
      }
    }
    m_stream << ":\n> Input Count: " << pokesim::Benchmark::inputCount << " | Sample: " << pokesim::Benchmark::sample
             << " | Sample RNG State: " << pokesim::Benchmark::sampleRngState;
    if (pokesim::Benchmark::iteration > 1) {
      m_stream << " | Iteration: " << pokesim::Benchmark::iteration;
    }
    m_stream << "\n" << result.getSourceInfo();
    if (result.hasExpression()) {
      m_stream << "\n" << result.getExpressionInMacro();
    }
    if (result.hasExpandedExpression()) {
      m_stream << "\n  " << result.getExpandedExpression();
    }
    for (const auto& message : stats.infoMessages) {
      if (message.type != Catch::ResultWas::Info) {
        m_stream << "\n- " << message.message;
      }
    }

    m_stream << "\n\n";
  }
};
