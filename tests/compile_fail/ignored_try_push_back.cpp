#include <ecpp/static_vector.hpp>

// The result says whether the element was added, so ignoring it is a warning.
void append(ecpp::static_vector<int, 4> &values) { values.try_push_back(1); }
