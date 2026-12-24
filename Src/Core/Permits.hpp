// =============================================================================
// ARBS Studio - Core : Permits.hpp
// Formularet e lejeve (Data/permits.json), vendimi per projektuesit dhe deklaratat.
// =============================================================================
#ifndef ARBS_CORE_PERMITS_HPP
#define ARBS_CORE_PERMITS_HPP

#include "Catalog.hpp"
#include "Reports.hpp"

namespace ARBS {

class Permits {
public:
	// Seksionet e plota te formularit me vlerat: ato te ruajtura ne projekt ("formularet"), pastaj nga projekti/zyra/modeli
	static Json::Value Form (const Catalog& cat, const std::string& id, const Json::Value& project, const Json::Value& office, const Json::Value& model);
	// HTML + DOCX i redaktueshem
	static std::vector<ReportOutput> FormReport (const Json::Value& form, const Json::Value& project, const Json::Value& office);
	// Projektuesit sipas roleve: [{ id, name, part, emri, titulli, licenca }] (project "projektuesit_roleve"; arkitekti nga profili i zyres)
	static Json::Value Designers (const Catalog& cat, const Json::Value& project, const Json::Value& office);
	// kind: "vendimi" ose "deklaratat"
	static std::vector<ReportOutput> DesignerDocs (const Json::Value& designers, const std::string& kind, const Json::Value& project, const Json::Value& office);
};

}	// namespace ARBS

#endif
