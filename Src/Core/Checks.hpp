// =============================================================================
// ARBS Studio - Core : Checks.hpp
// Kontrollet e dimensionimit (09.1 hapesirat, 09.2 shkallet, 09.3 rampat) dhe te qasshmerise (09.4).
// Kriteret vijne nga Data/checks.json (te zyres, te redaktueshme) dhe raporti i shenon me burimin.
// =============================================================================
#pragma once

#include "Catalog.hpp"
#include "Json.hpp"
#include "Reports.hpp"

#include <string>
#include <vector>

namespace ARBS {

class Checks {
public:
	// cdo rresht: { item, story, value, limit, ok, note }
	static Json::Value Rooms (const Json::Value& criteria, const Json::Value& model);
	static Json::Value Stairs (const Json::Value& criteria, const Json::Value& model, bool collective);
	// ramps: [{ name, length (m, projeksioni horizontal), height (m), kind: "pedestrian"|"vehicle" }]
	static Json::Value Ramps (const Json::Value& criteria, const Json::Value& ramps);
	static Json::Value Accessibility (const Json::Value& criteria, const Json::Value& model, const Json::Value& project);
	// te gjitha kontrollet ne formatin e raportit te perputhshmerise: { area, req, source, value, result }
	static Json::Value ComplianceRows (const Json::Value& criteria, const Json::Value& model, const Json::Value& project);
	// kind: "rooms" | "stairs" | "ramps" | "access" | "" (te gjitha)
	static std::vector<ReportOutput> Report (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& model, const std::string& kind);
	static bool IsCollective (const Json::Value& project);
};

}	// namespace ARBS
