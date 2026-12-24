// =============================================================================
// ARBS Studio - Core : DynamicPlan.hpp
// Plani dinamik (Gantt) i punimeve me kalendarin e punes te Kosoves.
// Varesite: FS (mbaron-fillon) dhe SS (fillon-fillon) me vonese ne dite pune.
// =============================================================================
#pragma once

#include "KosovoCalendar.hpp"
#include "Json.hpp"

#include <set>
#include <string>
#include <vector>

namespace ARBS {

struct PlanLink {
	std::string predecessor;
	std::string type = "FS";		// FS ose SS
	int         lag = 0;			// dite pune (mund te jete negative per mbivendosje)
};

struct PlanTask {
	std::string id;
	std::string wbs;				// p.sh. "3.2"
	std::string group;				// faza / grupi i punimeve
	std::string name;
	int         duration = 1;		// dite pune (0 = pike kontrolli / milestone)
	bool        weatherSensitive = false;
	std::string crew;
	std::string notes;
	std::vector<PlanLink> links;

	// rezultatet
	Date es, ef, ls, lf;
	int  totalFloat = 0;
	bool critical = false;
	int  calendarDays = 0;
};

// Cfare permban modeli arkitektonik (per te perfshire vetem punimet e nevojshme).
// known = false: modeli nuk eshte lexuar / s'ka elemente -> nuk filtrohet asgje.
struct ModelFeatures {
	bool known = false;
	std::set<std::string> has;		// "facade", "facade:etics", "facade:vent", "roof", "roof:flat", "roof:pitched", "roof:green",
									// "stairs", "openings", "windows", "doors", "basementWalls"
	bool Allows (const std::string& f) const { return !known || has.count (f) > 0; }
	bool Has (const std::string& f) const { return known && has.count (f) > 0; }
	static ModelFeatures FromModel (const Json::Value& model);
	Json::Value ToJson () const;
};

// Pozicion i shabllonit qe u la jashte sepse modeli nuk e permban
struct PlanExclusion {
	std::string id;
	std::string name;
	std::string reason;
};

struct PlanParameters {
	Date        start;
	double      grossArea = 300.0;	// m2 BTS
	int         floorsAbove = 2;	// kate mbi toke (perfshire perdhesen)
	int         floorsBelow = 0;	// bodrum
	bool        saturdayWorking = false;
	bool        winterStopForWeatherTasks = true;
	int         winterFromMonth = 12, winterFromDay = 15;
	int         winterToMonth = 2,  winterToDay = 28;
	std::vector<DateRange> collectiveLeave;	// pushime kolektive
	std::string projectName;
	ModelFeatures model;					// vetem punimet qe i ka modeli
	std::vector<PlanExclusion> excluded;	// plotesohet nga komanda, per raportin
};

// Blloku i nje kompleksi (plani sipas blloqeve)
struct PlanBlock {
	std::string code;				// B1, B2 ...
	std::string name;
	double      grossArea = 300.0;
	int         floorsAbove = 2;
	int         floorsBelow = 0;
	bool        hasModel = false;	// model.known vlen per bllokun
	ModelFeatures model;
};

class DynamicPlan {
public:
	// Krijon detyrat nga shablloni (Data/plan_template.json) dhe parametrat e projektit
	static std::vector<PlanTask> FromTemplate (const Json::Value& tmpl, const PlanParameters& p);
	// Kompleks me blloqe: punimet e perbashketa nje here, pastaj zinxhiri i punimeve per cdo bllok
	// (ID "B1:konstr", grupi "B1 - ..."), blloku k fillon "offsetDays" dite pune pas bllokut k-1 (SS).
	// sharedFoundation: germimi, themelet dhe bodrumi jane te perbashketa (common.grossArea = siperfaqja e tyre).
	static std::vector<PlanTask> FromTemplateMulti (const Json::Value& tmpl, const PlanParameters& common,
													const std::vector<PlanBlock>& blocks, bool sharedFoundation, int offsetDays);
	// Pozicionet e shabllonit qe modeli nuk i ka (jo bodrumi sipas parametrave) (p.sh. kulmi i pjerret kur modeli s'ka kulm)
	static std::vector<PlanExclusion> Excluded (const Json::Value& tmpl, const PlanParameters& p);
	static std::string BlockOf (const PlanTask& t);		// "B1" per "B1:konstr", "" per punimet e perbashketa

	static std::vector<PlanTask> FromJson (const Json::Value& tasks);
	static Json::Value           ToJson (const std::vector<PlanTask>& tasks);

	// Llogarit datat (CPM) me kalendarin e dhene. Kthen "" ose mesazh gabimi (cikel etj.)
	static std::string Schedule (std::vector<PlanTask>& tasks, const KosovoCalendar& cal, const Date& projectStart);

	static void ConfigureCalendar (KosovoCalendar& cal, const PlanParameters& p);
	static Date ProjectFinish (const std::vector<PlanTask>& tasks);
};

}	// namespace ARBS
