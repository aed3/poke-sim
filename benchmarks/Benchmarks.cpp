#include "Benchmarks.hpp"

CATCH_REGISTER_REPORTER("benchmark", BenchmarkReporter)

int main(int argc, char* argv[]) {
  Catch::Session session;

  session.cli(session.cli() | pokesim::Benchmark::cliOptions());
  session.configData().runOrder = Catch::TestRunOrder::Declared;

  if (int returnCode = session.applyCommandLine(argc, argv)) {
    return returnCode;
  }

  if (pokesim::Benchmark::forChosenRandomInput()) {
    session.configData().testsOrTags.push_back("[" + (std::string)pokesim::Benchmark::RANDOM_INPUTS_TAG + "]");
  }

  return session.run();
}
