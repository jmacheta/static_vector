// Runs the fuzz target without libFuzzer. Without arguments: on random inputs that are the same in every run. With files that
// libFuzzer stored: on their contents, printing every operation, so that a finding can be rewritten as a unit test.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <vector>

extern bool print_operations;
extern "C" int LLVMFuzzerTestOneInput(std::uint8_t const *data, std::size_t size);

namespace {

void run_random_inputs() {
  constexpr int inputs = 2000;
  constexpr std::size_t input_size = 256;
  std::mt19937 generator; // the default seed, so that every run is the same
  std::vector<std::uint8_t> bytes(input_size);
  for(int i = 0; i != inputs; ++i) {
    for(auto &byte : bytes) {
      byte = static_cast<std::uint8_t>(generator() & 0xFFU);
    }
    LLVMFuzzerTestOneInput(bytes.data(), bytes.size());
  }
}

bool run_file(char const *path) {
  std::ifstream file(path, std::ios::binary);
  if(!file) {
    std::fprintf(stderr, "cannot open %s\n", path);
    return false;
  }
  std::vector<char> const content{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
  std::vector<std::uint8_t> const bytes(content.begin(), content.end());
  LLVMFuzzerTestOneInput(bytes.data(), bytes.size());
  return true;
}

} // namespace

int main(int argc, char **argv) {
  if(argc == 1) {
    run_random_inputs();
    return 0;
  }
  print_operations = true;
  bool ok = true;
  for(int i = 1; i < argc; ++i) {
    ok = run_file(argv[i]) && ok;
  }
  return ok ? 0 : 1;
}
