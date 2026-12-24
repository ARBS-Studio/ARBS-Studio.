// =============================================================================
// ARBS Studio - shtresa Archicad : ProfileBuilder.cpp
// Profilet komplekse (Profile Manager) nga Data/profiles.json, sipas shembullit zyrtar Attribute_Test.
// =============================================================================
#include "ProfileVectorImage.hpp"
#include "OverriddenAttributes.hpp"
#include "ProfileAdditionalInfo.hpp"

#include "AC/CompositeBuilder.hpp"
#include "AC/TemplateSetup.hpp"

#include "API_AttributeIndexUtils.hpp"

#include <algorithm>

namespace ARBS {
namespace AC {

static std::string ProfileName (const Json::Value& p) { return p.GetString ("code") + " " + p.GetString ("name"); }

// profili gjendet sipas kodit "PR-001", edhe nese perdoruesi ia ka ndryshuar emrin
static bool ProfileExists (const std::string& code)
{
	GS::Array<API_Attribute> attrs;
	ACAPI_Attribute_GetAttributesByType (API_ProfileID, attrs);
	for (const API_Attribute& a : attrs) {
		API_Attribute full {};
		GS::UniString n;
		full.header.typeID = API_ProfileID;
		full.header.index = a.header.index;
		full.header.uniStringNamePtr = &n;
		if (ACAPI_Attribute_Get (&full) == NoError && ToUtf8 (n).compare (0, code.size (), code) == 0) return true;
	}
	return false;
}

static bool AddPart (ProfileVectorImage* image, const Json::Value& part, const API_AttributeIndex& material)
{
	const Json::Value& pts = part["p"];
	const Int32 n = static_cast<Int32> (pts.Size ()) + 1;	// kontur i mbyllur: pika e pare perseritet
	std::vector<Coord> coords (static_cast<size_t> (n) + 1, Coord (0.0, 0.0));
	for (Int32 i = 1; i <= n; ++i) {
		const Json::Value& p = pts[static_cast<size_t> ((i - 1) % (n - 1))];
		coords[static_cast<size_t> (i)] = Coord (p[0].AsNumber () / 100.0, p[1].AsNumber () / 100.0);
	}
	GSHandle addInfo = BMAllocateHandle (static_cast<GSSize> (sizeof (ProfileItem) + static_cast<size_t> (n + 1) * sizeof (ProfileEdgeData)), ALLOCATE_CLEAR, 0);
	if (addInfo == nullptr) return false;
	ProfileItem* item = reinterpret_cast<ProfileItem*> (*addInfo);
	item->obsoletePriorityValue = 0;
	item->profileItemVersion = ProfileItemVersion;
	item->SetCutEndLinePen (1);
	item->SetCutEndLineType (ADB::SolidLineAttributeIndex);
	item->SetVisibleCutEndLines (true);
	item->SetCore (part.GetBool ("core", false));
	ProfileEdgeData* edges = reinterpret_cast<ProfileEdgeData*> (reinterpret_cast<char*> (*addInfo) + sizeof (ProfileItem));
	edges[0].SetPen (0);
	edges[0].SetLineType (ADB::InvalidAttributeIndex);
	edges[0].SetMaterial (ADB::InvalidAttributeIndex);
	edges[0].SetFlags (0);
	for (Int32 i = 1; i <= n; ++i) {
		edges[i].SetPen (1);
		edges[i].SetLineType (ADB::SolidLineAttributeIndex);
		edges[i].SetMaterial (ADB::InvalidAttributeIndex);		// siperfaqja nga materiali i ndertimit
		edges[i].SetFlags (ProfileEdgeData::IsVisibleLineFlag);
	}
	GX::Pattern::HatchTran trafo;
	trafo.SetGlobal ();
	const UInt32 ends[2] = { 0, static_cast<UInt32> (n) };
	bool ok = true;
	try {
		image->AddHatchObsolete (true, VBAttr::ExtendedPen (1), ADB::SolidLineAttributeIndex, API2AC_AttrIndex (material), ADB::CreateAttributeIndex (1),
								 VBAttr::OverriddenExtendedPen (), VBAttr::OverriddenPen (), trafo, 1, ends, n, coords.data (), nullptr, 0, addInfo, nullptr);
	} catch (const GS::Exception&) {
		ok = false;
	}
	BMKillHandle (&addInfo);
	return ok;
}

Json::Value CompositeBuilder::ProfileList ()
{
	Json::Value list = Json::Value::MakeArray ();
	for (const Json::Value& p : GetCatalog ().Profiles ()["profiles"].AsArray ()) {
		Json::Value o = p;
		o.Set ("exists", ProfileExists (p.GetString ("code")));
		list.Push (o);
	}
	return list;
}

Json::Value CompositeBuilder::CreateProfiles (const std::vector<std::string>& codes)
{
	Json::Value report = Json::Value::MakeObject ();
	report.Set ("materials", 0);
	report.Set ("updated", 0);
	report.Set ("profiles", 0);
	report.Set ("errors", Json::Value::MakeArray ());
	TemplateSetup::RunCommand ("ARBS: Profilet", [&] () -> GSErrCode {
		for (const Json::Value& p : GetCatalog ().Profiles ()["profiles"].AsArray ()) {
			const std::string code = p.GetString ("code");
			if (std::find (codes.begin (), codes.end (), code) == codes.end () || ProfileExists (code)) continue;
			API_AttributeDefExt defs {};
			defs.profile_vectorImageItems = new ProfileVectorImage ();
			bool ok = true;
			for (const Json::Value& part : p["parts"].AsArray ()) {
				const Material* m = GetCatalog ().FindMaterial (part.GetString ("m"));
				API_AttributeIndex idx;
				if (m == nullptr || !EnsureMaterial (*m, false, &idx, report) || !AddPart (defs.profile_vectorImageItems, part, idx)) { ok = false; break; }
			}
			GSErrCode err = APIERR_GENERAL;
			if (ok) {
				GS::UniString name = ToUni (ProfileName (p));
				API_Attribute attr {};
				attr.header.typeID = API_ProfileID;
				attr.header.uniStringNamePtr = &name;
				for (const Json::Value& u : p["use"].AsArray ()) {
					if (u.AsString () == "wall") attr.profile.wallType = true;
					if (u.AsString () == "beam") attr.profile.beamType = true;
					if (u.AsString () == "column") attr.profile.coluType = true;
				}
				err = ACAPI_Attribute_CreateExt (&attr, &defs);
			}
			ACAPI_DisposeAttrDefsHdlsExt (&defs);
			if (err == NoError) report.Set ("profiles", report.GetInt ("profiles") + 1);
			else report["errors"].Push (Json::Value (code + " (kodi " + std::to_string (static_cast<long long> (err)) + ")"));
		}
		return NoError;
	});
	return report;
}

}	// namespace AC
}	// namespace ARBS
