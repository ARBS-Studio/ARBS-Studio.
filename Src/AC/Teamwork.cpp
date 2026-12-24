// =============================================================================
// ARBS Studio - Archicad : Teamwork.cpp
// =============================================================================
#include "AC/Teamwork.hpp"

#include "AC/ArbsUtils.hpp"


namespace ARBS {
namespace AC {

namespace {

void ReleaseProjectInfo (API_ProjectInfo& i)
{
	delete i.location;      i.location = nullptr;
	delete i.location_team; i.location_team = nullptr;
	delete i.projectPath;   i.projectPath = nullptr;
	delete i.projectName;   i.projectName = nullptr;
}

struct ProjectInfoHolder {
	API_ProjectInfo info {};
	bool ok = false;
	ProjectInfoHolder () { ok = ACAPI_ProjectOperation_Project (&info) == NoError; }
	// API_ProjectInfo i liron vete treguesit ne destruktor (API 28+): pas fshirjes i bejme nullptr,
	// perndryshe destruktori i fshin perseri dhe Archicad-i rrezohet (v0.7-v1.0.0, nisja e paletes).
	~ProjectInfoHolder () { ReleaseProjectInfo (info); }
};

}	// namespace

bool Teamwork::IsTeamwork ()
{
	ProjectInfoHolder p;
	return p.ok && p.info.teamwork;
}

Json::Value Teamwork::Status ()
{
	ProjectInfoHolder p;
	Json::Value r = Json::Value::MakeObject ();
	const bool tw = p.ok && p.info.teamwork;
	r.Set ("teamwork", tw);
	if (p.ok && p.info.projectName != nullptr) r.Set ("project", ToUtf8 (*p.info.projectName));
	if (tw) {
		r.Set ("online", ACAPI_Teamwork_IsOnline ());
		GS::UniString user;
		if (ACAPI_Teamwork_GetUsernameFromId (p.info.userId, &user) == NoError) r.Set ("user", ToUtf8 (user));
	}
	return r;
}

std::string Teamwork::Prepare (const std::vector<TeamworkNeed>& needs)
{
	if (!IsTeamwork ()) return std::string ();
	std::string missing, reserved;
	for (const TeamworkNeed& n : needs) {
		bool has = false;
		if (ACAPI_Teamwork_GetTWAccessRight (n.right, &has) != NoError || !has) {
			missing += (missing.empty () ? "" : ", ") + std::string (n.rightName);
			continue;
		}
		if (n.lockable == nullptr) continue;
		const API_Guid g = ACAPI_Teamwork_FindLockableObjectSet (GS::UniString (n.lockable));
		if (g == APINULLGuid || ACAPI_Teamwork_HasDeleteModifyRight (g)) continue;
		if (ACAPI_Teamwork_ReserveLockable (g, nullptr, true) != NoError || !ACAPI_Teamwork_HasDeleteModifyRight (g))
			reserved += (reserved.empty () ? "" : ", ") + std::string (n.rightName);
	}
	if (!missing.empty ())
		return "Teamwork: roli juaj nuk ka t\xC3\xAB drejt\xC3\xABn p\xC3\xABr: " + missing + ". K\xC3\xABrkojini menaxherit t\xC3\xAB projektit.";
	if (!reserved.empty ())
		return "Teamwork: nuk u rezervuan: " + reserved + " (i ka rezervuar nj\xC3\xAB an\xC3\xABtar tjet\xC3\xABr). Provoni pasi t\xC3\xAB lirohen.";
	Log::Write ("Teamwork: te drejtat dhe rezervimet ne rregull");
	return std::string ();
}

std::vector<TeamworkNeed> Teamwork::ForTemplate ()
{
	return { { APILayersCreate, "krijimi i shtresave", "LayerSettingsDialog" },
			 { APIViewsAndFoldersCreate, "krijimi i pamjeve dhe dosjeve", nullptr },
			 { APILayoutsAndSubsetsCreate, "krijimi i flet\xC3\xABve dhe subset-eve", nullptr } };
}
std::vector<TeamworkNeed> Teamwork::ForComposites ()
{
	return { { APIBuildingMaterialsCreate, "krijimi i materialeve t\xC3\xAB nd\xC3\xABrtimit", "BuildingMaterials" },
			 { APICompositesCreate, "krijimi i kompozitave", "Composites" } };
}
std::vector<TeamworkNeed> Teamwork::ForLocation () { return { { APIProjectLocation, "lokacioni i projektit", "GeoLocation" } }; }
std::vector<TeamworkNeed> Teamwork::ForProjectInfo () { return { { APIProjectInfo, "Project Info", "ProjectInfo" } }; }
std::vector<TeamworkNeed> Teamwork::ForFavorites () { return { { APIFavoritesCreate, "krijimi i Favorites", "Favorites" } }; }
std::vector<TeamworkNeed> Teamwork::ForPenSets () { return { { APIPenSetsCreate, "krijimi i Pen Sets", "PenTables" } }; }

}	// namespace AC
}	// namespace ARBS
