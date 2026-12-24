// =============================================================================
// ARBS Studio - Add-On per Archicad 28, 29 dhe me te reja
// Pika hyrese e add-on-it: regjistrimi i menyse "ARBS Studio" dhe i paletes.
// =============================================================================
#include "APIEnvir.h"
#include "ACAPinc.h"

#include "ResourceIds.hpp"
#include "RS.hpp"

#include "AC/ArbsPalette.hpp"
#include "AC/ArbsUtils.hpp"
#include "AC/MenuLanguage.hpp"
#include "AC/ProjectStore.hpp"
#include "Core/Catalog.hpp"

#include <cstdio>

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

// Tekstet e menyse ne gjuhen e zgjedhur (celesi i perkthimit = emri shqip nga Data/menu.json)
int ARBS::AC::ApplyMenuLanguage (const std::string& lang)
{
	const ARBS::Catalog& cat = ARBS::AC::GetCatalog ();
	int changed = 0;
	auto set = [&] (short resId, Int32 index, const std::string& sq) {
		API_MenuItemRef ref {};
		ref.menuResID = resId;
		ref.itemIndex = index;
		GS::UniString text = ARBS::AC::ToUni (cat.Translate (lang, sq));
		if (ACAPI_MenuItem_SetMenuItemText (&ref, nullptr, &text) == NoError) ++changed;
	};
	set (ID_ARBS_MENU, 1, "Paleta ARBS Studio");
	for (Int32 g = 0; g < ARBS_MENU_GROUPS; ++g) {
		const short resId = static_cast<short> (ID_ARBS_MENU + 1 + g);
		if (!kMenuGroupSingle[g]) {
			// titulli i nenmenyse (nese Archicad e lejon; perndryshe mbetet ne shqip)
			char code[8];
			std::snprintf (code, sizeof (code), "%02d. ", static_cast<int> (g + 1));
			API_MenuItemRef ref {};
			ref.menuResID = resId;
			ref.itemIndex = 0;
			GS::UniString title = ARBS::AC::ToUni (std::string (code) + cat.Translate (lang, kMenuGroupNames[g]));
			if (ACAPI_MenuItem_SetMenuItemText (&ref, nullptr, &title) == NoError) ++changed;
		}
		for (Int32 i = 0; i < ARBS_MENU_MAX_ITEMS; ++i) {
			const char* name = kMenuNames[g][i];
			if (name == nullptr || name[0] == '\0') continue;
			set (resId, i + 1, name);
		}
	}
	return changed;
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

	// gjuha e perdoruesit (profili i zyres); shqipja eshte ne burimet GRC
	{
		std::string lang = ARBS::AC::ProjectStore::LoadOffice ().GetString ("gjuha", "sq-AL");
		if (lang == "en-GB") lang = "en-US";	// v0.6.0 kishte en-GB
		if (lang != "sq-AL" && !lang.empty ()) ARBS::AC::ApplyMenuLanguage (lang);
	}

	err = ACAPI_Notification_CatchSelectionChange (ArbsPalette::SelectionChangeHandler);
	if (err != NoError) return err;

	return ArbsPalette::RegisterPaletteControlCallBack ();
}

GSErrCode FreeData (void)
{
	return NoError;
}
