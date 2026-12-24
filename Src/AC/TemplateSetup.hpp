// =============================================================================
// ARBS Studio - shtresa Archicad : TemplateSetup.hpp
// Krijon template-in e punes ne shqip: shtresat, kombinimet e shtresave,
// strukturen e View Map sipas fazave dhe Layout Book (subset + fleta).
// =============================================================================
#pragma once

#include "AC/ArbsUtils.hpp"

namespace ARBS {
namespace AC {

struct SetupOptions {
	bool layers = true;
	bool combinations = true;
	bool viewMap = true;
	bool layoutBook = true;
	bool perStoreySheets = true;
	std::vector<std::string> phases = { "PK", "PI", "PKR", "PZ" };
};

class TemplateSetup {
public:
	// Kthen raport JSON: { created:{layers,combinations,folders,views,subsets,layouts}, skipped, errors[] }
	static Json::Value Run (const SetupOptions& opt);

	// Pa ndryshuar asgje: cka do te krijohet, cka ekziston dhe cka do te perditesohet (Preview -> Konfirmo)
	static Json::Value Preview (const SetupOptions& opt);

	// Komande me Undo (vetem per elemente; atributet kerkojne RunCommand)
	static GSErrCode RunUndoable (const char* name, const std::function<GSErrCode ()>& fn);
	// Tabela e fletes (kornize, te dhenat e projektit me autotext, logoja) ne masterat ARBS A4-A0
	static Json::Value TitleBlockInfo ();
	static Json::Value CreateTitleBlocks (const Json::Value& office, const std::string& logoPng);
	static GSErrCode RunCommand (const char* name, const std::function<GSErrCode ()>& fn);

	static bool FindAttributeByName (API_AttrTypeID type, const GS::UniString& name, API_AttributeIndex* index);

private:
	static int CreateLayers (Json::Value& report);
	static int CreateCombinations (Json::Value& report);
	static void CreateViewMap (const SetupOptions& opt, Json::Value& report);
	static void CreateLayoutBook (const SetupOptions& opt, Json::Value& report);
};

}	// namespace AC
}	// namespace ARBS
