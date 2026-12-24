// =============================================================================
// ARBS Studio - shtresa Archicad : ProjectStore.hpp
//  - Profili i zyres: ruhet ne preferencat e Archicad-it (vlen per te gjitha projektet)
//  - Te dhenat e projektit dhe plani dinamik: ruhen brenda skedarit .pln (ModulData)
//  - Sinkronizimi me Project Info (autotekstet) te Archicad-it
// =============================================================================
#pragma once

#include "AC/ArbsUtils.hpp"

namespace ARBS {
namespace AC {

class ProjectStore {
public:
	static Json::Value LoadOffice ();
	static bool        SaveOffice (const Json::Value& office);

	// Ruajtja e te dhenave te projektit dhe te planit dinamik. Gjendja e meparshme futet
	// automatikisht ne historine e versioneve ("ARBS_History"), me arsyen e dhene.
	static Json::Value LoadProject ();
	static bool        SaveProject (const Json::Value& project, const std::string& reason = std::string ());

	static Json::Value LoadPlan ();
	static bool        SavePlan (const Json::Value& plan, const std::string& reason = std::string ());

	// Historia e versioneve: lista dhe rikthimi i nje versioni (gjendja aktuale ruhet me pare)
	static Json::Value LoadHistory ();
	static bool        RestoreRevision (int id, std::string* kind, std::string* error);

	// Shkruan fushat ne Project Info (autotekste ekzistuese ose te reja "ARBS ...")
	static Json::Value PushToProjectInfo (const Json::Value& project, const Json::Value& office);

	// Office me logon e paracaktuar ARBS nese mungon
	static Json::Value OfficeForReports ();

	// Te dhena te vogla te add-on-it ne skedarin .pln (pa versione)
	static Json::Value LoadModulData (const char* name);
	static bool        SaveModulData (const char* name, const Json::Value& v);
};

}	// namespace AC
}	// namespace ARBS
