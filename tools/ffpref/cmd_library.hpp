// ffpref check-library (cmd_library.cpp)
#pragma once
#include <string>

/**
 * The port's mathffp.library against the reference data: ffpgen -l under
 * volamos (else in the emulator through amiga_run), its text compared with
 * the reference.  Returns 0 = equal, 1 = differ or failed, 77 = neither
 * volamos nor an emulator.
 */
int check_library(const std::string &me, const std::string &ffpgen, const std::string &library,
                  const std::string &reference, const std::string &amiga_run, const std::string &work);
