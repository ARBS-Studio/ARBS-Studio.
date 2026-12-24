// =============================================================================
// ARBS Studio - Core : Details.hpp
// Biblioteka e detajeve (10.1-10.5): prerje skematike SVG te lidhjeve kryesore, te vizatuara
// nga kompozitat ARBS qe perdoren ne model (shtresat, trashesite, materialet) me legjenden dhe psi.
// =============================================================================
#pragma once

#include "Catalog.hpp"
#include "Json.hpp"
#include "Reports.hpp"

#include <string>
#include <vector>

namespace ARBS {

class Details {
public:
	// kompozita me siperfaqen me te madhe ne model qe perputhet me "MJ" ose "DY-001|TH-001"; nullptr nese s'ka
	static const Composite* PickComposite (const Catalog& cat, const Json::Value& model, const std::string& pattern);
	// detajet qe mund te vizatohen per kete model: [{ id, group, name, kind, wall, slab, roof, psi }]
	static Json::Value Available (const Catalog& cat, const Json::Value& model, const std::string& group);
	static std::string Svg (const Catalog& cat, const Json::Value& detail, const Json::Value& model);
	// group: "" = te gjitha, "wall", "foundation", "roof", "window", "bridge"
	static std::vector<ReportOutput> Library (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& model, const std::string& group);
};

}	// namespace ARBS
