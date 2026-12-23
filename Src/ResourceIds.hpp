#ifndef ARBS_RESOURCEIDS_HPP
#define ARBS_RESOURCEIDS_HPP

// -----------------------------------------------------------------------------
// ARBS Studio - identifikuesit e burimeve (resources)
// -----------------------------------------------------------------------------

#define ID_ADDON_INFO			32000
#define ID_ARBS_MENU			32500	// 32500 = paleta, 32501..32517 = grupet 01..17 (nje STR# per grup)
#define ID_ARBS_MENU_COUNT		18
#define ID_ARBS_MENU_PROMPT		32520	// 32520..32537
#define ID_ARBS_PALETTE			32600
#define ID_ARBS_ICON			10001

// Menyja gjenerohet nga Data/menu.json me Tools-ARBS/gen_menu.py (RINT/AddOn.grc + Src/AC/MenuActions.inc)

// -----------------------------------------------------------------------------
// MDID - identifikuesi i add-on-it te Graphisoft.
// Per shperndarje (jo vetem ne modalitetin DEMO te Archicad-it) regjistrohuni falas
// ne https://archicadapi.graphisoft.com (Profile > Add-Ons) dhe vendosni ketu
// Developer ID dhe Local ID qe merrni. Vlerat 1/1 punojne vetem ne DEMO.
// -----------------------------------------------------------------------------
#ifndef ARBS_MDID_DEVELOPER
#define ARBS_MDID_DEVELOPER		1126387554
#endif
#ifndef ARBS_MDID_LOCAL
#define ARBS_MDID_LOCAL			2155621591
#endif

#endif
