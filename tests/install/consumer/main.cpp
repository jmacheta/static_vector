#include <ecpp/static_vector.hpp>

int main() {
  ecpp::static_vector<int, 4> const values{1, 2};
  return values.size() == 2 ? 0 : 1;
}
