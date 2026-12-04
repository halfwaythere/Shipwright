#pragma once

#include "soh/cvar_prefixes.h"

#define CVAR_IMP_DISABLE_ALL_NAME CVAR_SETTING("IMP_DisableAll")
#define CVAR_IMP_DISABLE_ALL_VALUE CVarGetInteger(CVAR_IMP_DISABLE_ALL_NAME, 0)
