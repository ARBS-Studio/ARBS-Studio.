// =============================================================================
// ARBS Studio - Core : Catalog.hpp
// Katalogu i te dhenave (Data/*.json): materialet, kompozitat, shtresat, fazat,
// komunat, festat, shablloni i planit dinamik dhe shabllonet e dokumenteve.
// =============================================================================
#pragma once

#include "BuildingPhysics.hpp"
#include "Json.hpp"
#include "Solar.hpp"

#include <deque>
#include <map>
#include <string>
#include <vector>

namespace ARBS {

struct City {
	std::string id;
	std::string name;
	double lat = 0.0, lon = 0.0, alt = 0.0;
};

class Catalog {
public:
	Catalog () = default;
	Catalog (const Catalog& o) { *this = o; }		// shtresat tregojne te materialet e ketij katalogu, jo te burimit
	Catalog& operator= (const Catalog& o);

	static const std::vector<std::string>& FileNames ();	// emrat e skedareve te te dhenave

	bool LoadFromDirectory (const std::string& dir, std::string* error = nullptr);
	bool LoadFromStrings (const std::map<std::string, std::string>& files, std::string* error = nullptr);

	const std::deque<Material>&  Materials () const  { return materials; }
	const std::vector<Composite>& Composites () const { return composites; }
	const std::vector<City>&      Cities () const     { return cities; }
	const Material*  FindMaterial (const std::string& id) const;
	const Composite* FindComposite (const std::string& code) const;
	const City*      FindCity (const std::string& idOrName) const;

	double      UMax (const std::string& key) const;
	std::string UMaxLabel (const std::string& key) const;
	std::string UMaxSource () const { return compositesJson.GetString ("umaxSource"); }

	Site          SiteFor (const std::string& cityId) const;
	GlaserClimate GlaserClimateFor (const std::string& cityId) const;

	const Json::Value& Holidays () const      { return holidaysJson; }
	const Json::Value& PlanTemplate () const  { return planJson; }
	const Json::Value& Phases () const        { return phasesJson; }
	const Json::Value& Layers () const        { return layersJson; }
	const Json::Value& Documents () const     { return documentsJson; }
	const Json::Value& Prices () const        { return pricesJson; }
	const Json::Value& Destinations () const  { return destinationsJson; }
	const Json::Value& CompositesJson () const { return compositesJson; }
	const Json::Value& Menu () const          { return menuJson; }		// Data/menu.json (17 grupet)
	const Json::Value& Checks () const        { return checksJson; }		// Data/checks.json
	const Json::Value& Details () const       { return detailsJson; }		// Data/details.json
	const Json::Value& Permits () const       { return permitsJson; }		// Data/permits.json
	const Json::Value& Profiles () const      { return profilesJson; }		// Data/profiles.json
	const Json::Value& Finishes () const      { return finishesJson; }		// Data/finishes.json
	const Json::Value& Standards () const     { return standardsJson; }		// Data/standards.json
	const Json::Value& GraphicStandard () const { return graphicJson; }	// Data/graphic_standard.json
	const Json::Value& ThermalBridges () const { return thermalBridgesJson; }	// Data/thermal_bridges.json
	const Json::Value& I18n () const          { return i18nJson; }		// { "en-US": {sq: tekst}, "de-DE": {...} }
	// Perkthimi i nje teksti shqip; kthen tekstin shqip kur mungon perkthimi ose lang = sq-AL
	std::string Translate (const std::string& lang, const std::string& sq) const;
	// Kompozitat e zyres (redaktori): shtohen ose zevendesojne ato me te njejtin kod; ne gabim mbetet katalogu i meparshem
	bool MergeComposites (const Json::Value& extra, std::string* error);
	const Json::Value* FindDestination (const std::string& code) const;
	const Json::Value& CitiesJson () const    { return citiesJson; }
	const Json::Value& MaterialsJson () const { return materialsJson; }

	// Lista e emrave te shrafurave te preferuara per materialin
	std::vector<std::string> FillCandidates (const std::string& materialId) const;

	// Permbledhje per UI (materiale + kompozita me U te llogaritur)
	Json::Value CompositeSummary () const;

	// "MJ-01" -> "MJ-001" (kodet para v1.1); muret ndarese "MN-01" -> "MB-002". Kodi i ri kthehet i pandryshuar; "" nese s'eshte kod.
	static std::string NormalizeCode (const std::string& code);
	// Trashesite e vendosura me dore ne projekt: { "MJ-001": [5, 5, 150, 250, 20] } ne mm, nje vlere per cdo shtrese
	bool ApplyThickness (const Json::Value& map, std::string* error);

private:
	bool Build (std::string* error);

	Json::Value materialsJson, compositesJson, citiesJson, holidaysJson, planJson, phasesJson, layersJson, documentsJson, pricesJson, destinationsJson, menuJson, i18nJson, thermalBridgesJson, finishesJson, standardsJson, graphicJson, checksJson, detailsJson, permitsJson, profilesJson;
	std::deque<Material>   materials;		// deque: adresat mbeten te qendrueshme
	std::vector<Composite> composites;
	std::vector<City>      cities;
	std::map<std::string, std::vector<std::string>> fills;
};

}	// namespace ARBS
