// =============================================================================
// ARBS Studio - Core : Insulation.hpp
// Kalkulatori i izolimit (trashesia per U te kerkuar, krahasimi i materialeve),
// rreziku i mykut ne siperfaqe (EN ISO 13788) dhe urat termike lineare (EN ISO 14683).
// =============================================================================
#pragma once

#include "BuildingPhysics.hpp"
#include "Catalog.hpp"
#include "Json.hpp"

#include <string>
#include <vector>

namespace ARBS {

struct InsulationOption {
	std::string materialId, name;
	double lambda = 0.0;
	double thickness = 0.0;		// m (e rrumbullakuar lart sipas hapit)
	double u = 0.0;				// U me kete trashesi
	double volume = 0.0;		// m3 (siperfaqja x trashesia)
	bool   hasPrice = false;	// cmimi vetem nga lista e cmimeve (asnje cmim i shpikur)
	std::string priceCode;
	double priceM2 = 0.0, cost = 0.0;
};

struct InsulationResult {
	std::string code;
	double targetU = 0.0, currentU = 0.0, area = 0.0;
	int    layer = -1;			// shtresa e izolimit qe zevendesohet (-1: shtohet)
	double rOthers = 0.0;		// R pa shtresen e izolimit (perfshire Rsi + Rse)
	std::string currentMaterial;
	double currentThickness = 0.0;
	std::vector<InsulationOption> options;
};

struct MouldResult {
	std::string code;
	double u = 0.0, fRsi = 0.0, fRsiMin = 0.0, thetaSi = 0.0, thetaSiMin = 0.0;
	bool ok = true;
};

class Insulation {
public:
	// shtresa e pare termoizoluese (grupi "Termoizolim"); -1 nese nuk ka
	static int InsulationLayer (const Composite& c);
	// trashesia per targetU per secilin material; prices = BillOfQuantities::PriceList, officePrices = {kodi: cmimi}
	static InsulationResult Calculate (const Catalog& cat, const Composite& c, double targetU, double area,
									   const std::vector<std::string>& materialIds, double stepCm,
									   const Json::Value& prices, const Json::Value& officePrices);
	// fRsi = 1 - U*0.25 kundrejt fRsi,min (phi_si <= 80 %), EN ISO 13788 kap. 5
	static MouldResult Mould (const Composite& c, double thetaI, double phiI, double thetaE);
	// urat termike: lengths {id: m}, psi {id: W/mK} (opsionale), envelopeArea m2
	static Json::Value ThermalBridges (const Json::Value& catalog, const Json::Value& lengths, const Json::Value& psiOverride, double envelopeArea);
	// gjatesite e paracaktuara nga modeli dhe projekti
	static Json::Value DefaultLengths (const Json::Value& catalog, const Json::Value& model, double footprint, double height, int floorsAbove, bool flatRoof);
	static double EnvelopeArea (const Catalog& cat, const Json::Value& model);
	static Json::Value ToJson (const InsulationResult& r);
};

}	// namespace ARBS
