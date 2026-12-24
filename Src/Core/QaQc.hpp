// =============================================================================
// ARBS Studio - Core : QaQc.hpp
// Kontrolli i cilesise (12.1-12.5): validimi BIM, gjeometria (elemente te dyfishta), materialet,
// dokumentacioni i fazes dhe raporti i gabimeve me ashpersine, vendin dhe korrigjimin.
// =============================================================================
#pragma once

#include "Catalog.hpp"
#include "Json.hpp"
#include "Reports.hpp"

#include <string>
#include <vector>

namespace ARBS {

class QaQc {
public:
	// cdo gabim: { id, category: bim|geometry|materials|docs, severity: error|warning|info, element, story, location, message, fix }
	// docs: { "T01": "2026-12-24 10:00", ... } dokumentet e gjeneruara nga ARBS per kete projekt
	static Json::Value Run (const Catalog& cat, const Json::Value& model, const Json::Value& project, const Json::Value& docs, const std::string& category);
	static std::vector<ReportOutput> Report (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& issues);
	// fushat e projektit qe kerkohen per dokumentet e fazes
	static std::vector<std::string> RequiredFields ();
};

}	// namespace ARBS
