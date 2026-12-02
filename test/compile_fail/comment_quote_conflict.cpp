#include "../../include/ss/setup.hpp"

using invalid_setup = ss::setup<ss::comment<'#'>, ss::quote<'#'>>;
static_assert(sizeof(invalid_setup) > 0);
