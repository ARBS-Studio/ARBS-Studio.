// =============================================================================
// ARBS Studio - Archicad : MenuLanguage.hpp
// Tekstet e menyse "ARBS Studio" sipas gjuhes se perdoruesit (sq-AL, en-GB, de-DE).
// Burimet GRC jane ne shqip; perkthimi vendoset ne kohe ekzekutimi me ACAPI_MenuItem_SetMenuItemText.
// =============================================================================
#pragma once

#include <string>

namespace ARBS {
namespace AC {

// Vendos tekstet e menyse per gjuhen; kthen numrin e artikujve te ndryshuar
int ApplyMenuLanguage (const std::string& lang);

}	// namespace AC
}	// namespace ARBS
