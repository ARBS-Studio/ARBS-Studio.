// =============================================================================
// ARBS Studio - Core : Revision.hpp
// Historia e versioneve te te dhenave te ARBS ne projekt (Master Spec 3.0, Pjesa 8 dhe 9).
//
// Dokumenti i historise (ruhet ne ModulData "ARBS_History"):
//   { "version": 1, "next": 7,
//     "entries": [ { "id": 6, "kind": "project" | "plan", "date": "2026-12-24 10:15",
//                    "author": "...", "reason": "...", "keys": ["paramasa", ...],
//                    "data": { ...gjendja PARA ndryshimit... } }, ... ] }
// Para cdo ruajtjeje, gjendja e meparshme futet ne histori (nese ndryshon nga e reja).
// Rikthimi ruan gjendjen aktuale si version te ri, pastaj vendos versionin e zgjedhur:
// keshtu edhe vete rikthimi mund te zhbehet.
// =============================================================================
#pragma once

#include "Json.hpp"

#include <string>
#include <vector>

namespace ARBS {

class Revision {
public:
	static constexpr int kSchema = 1;
	static constexpr size_t kLimitPerKind = 30;	// versionet me te vjetra fshihen

	// Shton gjendjen e meparshme ne histori. Kthen historine e re (e pandryshuar nese
	// "before" dhe "after" jane te njejta ose "before" eshte bosh).
	static Json::Value Push (const Json::Value& history, const std::string& kind, const Json::Value& before,
							 const Json::Value& after, const std::string& reason, const std::string& author,
							 const std::string& stamp);

	// Lista per paleten: pa "data", me numrin e celesave te ndryshuar.
	static Json::Value List (const Json::Value& history, const std::string& kind = std::string ());

	// Versioni sipas id; nullptr nese nuk ekziston.
	static const Json::Value* Find (const Json::Value& history, int id);

	// Celesat e nivelit te pare qe ndryshojne mes dy objekteve (te shtuar, te hequr ose te ndryshuar).
	static std::vector<std::string> ChangedKeys (const Json::Value& a, const Json::Value& b);

	static bool Same (const Json::Value& a, const Json::Value& b) { return a.Dump () == b.Dump (); }
};

}	// namespace ARBS
