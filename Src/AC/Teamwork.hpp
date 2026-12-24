// =============================================================================
// ARBS Studio - Archicad : Teamwork.hpp
// Puna ne Teamwork: gjendja e projektit, te drejtat e perdoruesit dhe rezervimi i
// grupeve te atributeve para cdo ndryshimi (Master Spec 3.0: "respekto Teamwork").
// =============================================================================
#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"

#include "Core/Json.hpp"

#include <string>
#include <vector>

namespace ARBS {
namespace AC {

struct TeamworkNeed {
	API_TWAccessRights right;
	const char* rightName;		// emri shqip per mesazhin
	const char* lockable;		// grupi qe rezervohet (ACAPI_Teamwork_FindLockableObjectSet), ose nullptr
};

class Teamwork {
public:
	// { teamwork, online, user, project }
	static Json::Value Status ();
	static bool IsTeamwork ();
	// Ne projekt Teamwork kontrollon te drejtat dhe rezervon grupet; kthen "" ose mesazhin per perdoruesin.
	// Ne projekt te zakonshem kthen gjithmone "".
	static std::string Prepare (const std::vector<TeamworkNeed>& needs);
	// Kerkesat e gatshme
	static std::vector<TeamworkNeed> ForTemplate ();
	static std::vector<TeamworkNeed> ForComposites ();
	static std::vector<TeamworkNeed> ForLocation ();
	static std::vector<TeamworkNeed> ForProjectInfo ();
	static std::vector<TeamworkNeed> ForFavorites ();
	static std::vector<TeamworkNeed> ForPenSets ();
};

}	// namespace AC
}	// namespace ARBS
