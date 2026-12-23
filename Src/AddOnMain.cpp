// =============================================================================
// ARBS Studio - Add-On per Archicad 28, 29 dhe me te reja
// Pika hyrese e add-on-it: regjistrimi i menyse "ARBS Studio" dhe i paletes.
// =============================================================================
#include "APIEnvir.h"
#include "ACAPinc.h"

#include "ResourceIds.hpp"
#include "RS.hpp"

#include "AC/ArbsPalette.hpp"

using ARBS::AC::ArbsPalette;

#include "AC/MenuActions.inc"

// Menyja "ARBS Studio": burimi 0 = paleta, burimet 1..17 = grupet 01..17 me nenmeny (Data/menu.json).
// Cdo artikull hap seksionin e paletes me veprimin e tij ("seksioni/veprimi"); artikujt "planned:GG:I"
// hapin faqen e moduleve ne zhvillim. Asnje artikull nuk e ndryshon modelin pa konfirmim ne palete.
static GSErrCode MenuCommandHandler (const API_MenuParams* menuParams)
{
	const Int32 k = static_cast<Int32> (menuParams->menuItemRef.menuResID) - ID_ARBS_MENU;
	if (k < 0 || k >= ID_ARBS_MENU_COUNT) return NoError;
	if (k == 0) {
		ArbsPalette::Toggle ();
		return NoError;
	}
	const Int32 g = k - 1;
	const Int32 i = static_cast<Int32> (menuParams->menuItemRef.itemIndex) - 1;
	if (g >= ARBS_MENU_GROUPS || i < 0 || i >= ARBS_MENU_MAX_ITEMS) return NoError;
	const char* action = kMenuActions[g][i];
	if (action == nullptr || action[0] == '\0') return NoError;
	ArbsPalette::CreateInstance ();
	// gjenerimet (pershkrimi, fizika, skemat ...) nisin menjehere; ndryshimet ne model kerkojne konfirmim
	ArbsPalette::GetInstance ().ShowSection (action, true);
	return NoError;
}

API_AddonType CheckEnvironment (API_EnvirParams* envir)
{
	RSGetIndString (&envir->addOnInfo.name, ID_ADDON_INFO, 1, ACAPI_GetOwnResModule ());
	RSGetIndString (&envir->addOnInfo.description, ID_ADDON_INFO, 2, ACAPI_GetOwnResModule ());
	return APIAddon_Preload;
}

GSErrCode RegisterInterface (void)
{
	// Menyja kryesore "ARBS Studio" (MenuCode_UserDef): nje burim per artikull, qe artikujt
	// te dalin direkt nen menyne (me shume artikuj ne nje burim Archicad krijon nenmeny).
	for (short k = 0; k < ID_ARBS_MENU_COUNT; ++k) {
		const GSFlags flags = (k == 0 || k == ID_ARBS_MENU_COUNT - 2) ? MenuFlag_SeparatorAfter : MenuFlag_Default;	// pas paletes dhe para "Rreth"
		const GSErrCode err = ACAPI_MenuItem_RegisterMenu (static_cast<short> (ID_ARBS_MENU + k), static_cast<short> (ID_ARBS_MENU_PROMPT + k), MenuCode_UserDef, flags);
		if (err != NoError) return err;
	}
	return NoError;
}

GSErrCode Initialize (void)
{
	GSErrCode err = NoError;
	for (short k = 0; k < ID_ARBS_MENU_COUNT; ++k) {
		err = ACAPI_MenuItem_InstallMenuHandler (static_cast<short> (ID_ARBS_MENU + k), MenuCommandHandler);
		if (err != NoError) return err;
	}

	err = ACAPI_Notification_CatchSelectionChange (ArbsPalette::SelectionChangeHandler);
	if (err != NoError) return err;

	return ArbsPalette::RegisterPaletteControlCallBack ();
}

GSErrCode FreeData (void)
{
	return NoError;
}
