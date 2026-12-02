#ifdef SSP_USE_SINGLE_HEADER
#include "../../ssp.hpp"
#else
#ifdef SSP_USE_SINGLE_HEADER
#include "../../ssp.hpp"
#else
#include "../../include/ss/setup.hpp"
#endif
#endif

using invalid_setup = ss::setup<ss::comment<'#'>, ss::escape<'#'>>;
static_assert(sizeof(invalid_setup) > 0);
