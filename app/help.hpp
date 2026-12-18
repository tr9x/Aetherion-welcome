#pragma once

#include "i18n.hpp"

// Plain-language explanation shown behind the "?" button of an option. The key is the option's
// Polish title; `pl` is empty when there is no text (the --check-help test catches that).
Text helpFor(const Text &title);
