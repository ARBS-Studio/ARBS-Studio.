// =============================================================================
// ARBS Studio - Core : Insulation.cpp
// =============================================================================
#include "Insulation.hpp"

#include <algorithm>
#include <cmath>

namespace ARBS {

int Insulation::InsulationLayer (const Composite& c)
{
	for (size_t i = 0; i < c.layers.size (); ++i)
		if (c.layers[i].material != nullptr && c.layers[i].material->group == "Termoizolim" && !c.layers[i].ventilated)
			return static_cast<int> (i);
	return -1;
}

static const Json::Value* FindPriceFor (const Json::Value& prices, const std::string& materialId)
{
	// pozicioni i pare qe mat shtresen e ketij materiali ("L:<material>:...")
	const std::string key = "L:" + materialId + ":";
	for (const Json::Value& it : prices["items"].AsArray ())
		for (const Json::Value& q : it["q"].AsArray ())
			if (q.IsArray () && q.Size () > 0 && q[static_cast<size_t> (0)].IsString () && q[static_cast<size_t> (0)].AsString ().rfind (key, 0) == 0)
				return &it;
	return nullptr;
}

InsulationResult Insulation::Calculate (const Catalog& cat, const Composite& c, double targetU, double area,
										const std::vector<std::string>& materialIds, double stepCm,
										const Json::Value& prices, const Json::Value& officePrices)
{
	InsulationResult r;
	r.code = c.code;
	r.targetU = targetU;
	r.area = area;
	const UResult now = BuildingPhysics::ComputeU (c, 0.0);
	r.currentU = now.u;
	r.layer = InsulationLayer (c);
	double rIns = 0.0;
	if (r.layer >= 0) {
		rIns = now.layerR[static_cast<size_t> (r.layer)];
		r.currentMaterial = c.layers[static_cast<size_t> (r.layer)].material->id;
		r.currentThickness = c.layers[static_cast<size_t> (r.layer)].thickness;
	}
	r.rOthers = now.rTotal - rIns;
	if (stepCm <= 0.0) stepCm = 1.0;
	std::vector<std::string> ids = materialIds;
	if (ids.empty () && !r.currentMaterial.empty ()) ids.push_back (r.currentMaterial);
	for (const std::string& id : ids) {
		const Material* m = cat.FindMaterial (id);
		if (m == nullptr || m->lambda <= 0.0 || targetU <= 0.0) continue;
		InsulationOption o;
		o.materialId = id;
		o.name = m->name;
		o.lambda = m->lambda;
		const double need = m->lambda * (1.0 / targetU - r.rOthers);
		const double cm = need <= 0.0 ? 0.0 : std::ceil (need * 100.0 / stepCm - 1e-9) * stepCm;
		o.thickness = cm / 100.0;
		o.u = 1.0 / (r.rOthers + o.thickness / m->lambda);
		o.volume = area * o.thickness;
		if (const Json::Value* it = FindPriceFor (prices, id)) {
			const std::string code = it->GetString ("code");
			const double base = officePrices[code].IsNumber () ? officePrices[code].AsNumber () : it->GetNumber ("p");
			o.hasPrice = true;
			o.priceCode = code;
			o.priceM2 = base + it->GetNumber ("pcm") * cm;
			o.cost = o.priceM2 * area;
		}
		r.options.push_back (o);
	}
	return r;
}

MouldResult Insulation::Mould (const Composite& c, double thetaI, double phiI, double thetaE)
{
	MouldResult m;
	m.code = c.code;
	m.u = BuildingPhysics::ComputeU (c, 0.0).u;
	const double rsi = 0.25;	// EN ISO 13788: Rsi = 0,25 m2K/W per vleresimin e mykut
	m.fRsi = 1.0 - m.u * rsi;
	m.thetaSi = thetaE + m.fRsi * (thetaI - thetaE);
	// presioni i avullit brenda; mykut i duhet phi_si <= 0,80
	const double pi = phiI * BuildingPhysics::SaturationPressure (thetaI);
	const double psMin = pi / 0.80;
	// temperatura me ps(theta) = psMin (theta >= 0, formula e kundert e EN ISO 13788)
	const double l = std::log (psMin / 610.5);
	m.thetaSiMin = 237.3 * l / (17.269 - l);
	m.fRsiMin = (m.thetaSiMin - thetaE) / (thetaI - thetaE);
	m.ok = m.fRsi >= m.fRsiMin;
	return m;
}

Json::Value Insulation::DefaultLengths (const Json::Value& catalog, const Json::Value& model, double footprint, double height, int floorsAbove, bool flatRoof)
{
	double openings = 0.0;
	for (const Json::Value& o : model["openings"].AsArray ())
		openings += 2.0 * (o.GetNumber ("width") + o.GetNumber ("height"));
	const double perimeter = footprint > 0.0 ? 4.0 * std::sqrt (footprint) : 0.0;	// vleresim: plan katror
	Json::Value out = Json::Value::MakeObject ();
	for (const Json::Value& j : catalog["junctions"].AsArray ()) {
		const std::string src = j.GetString ("length");
		double v = 0.0;
		if (src == "openings") v = openings;
		else if (src == "eaves") v = model["elements"].GetNumber ("E:roof:eaves:l");
		else if (src == "perimeter") v = perimeter;
		else if (src == "floors") v = perimeter * std::max (0, floorsAbove - 1);
		else if (src == "corners") v = 4.0 * height;
		if (j.GetString ("id") == "R" && flatRoof) v = perimeter;
		out.Set (j.GetString ("id"), std::round (v * 10.0) / 10.0);
	}
	return out;
}

Json::Value Insulation::ThermalBridges (const Json::Value& catalog, const Json::Value& lengths, const Json::Value& psiOverride, double envelopeArea)
{
	Json::Value rows = Json::Value::MakeArray ();
	double h = 0.0;
	for (const Json::Value& j : catalog["junctions"].AsArray ()) {
		const std::string id = j.GetString ("id");
		const double psi = psiOverride[id].IsNumber () ? psiOverride[id].AsNumber () : j.GetNumber ("psi");
		const double l = lengths.GetNumber (id);
		if (l <= 0.0) continue;
		Json::Value r = Json::Value::MakeObject ();
		r.Set ("id", id);
		r.Set ("name", j.GetString ("name"));
		r.Set ("psi", psi);
		r.Set ("length", l);
		r.Set ("h", psi * l);
		rows.Push (r);
		h += psi * l;
	}
	Json::Value out = Json::Value::MakeObject ();
	out.Set ("rows", rows);
	out.Set ("hTB", h);
	out.Set ("envelopeArea", envelopeArea);
	out.Set ("deltaU", envelopeArea > 0.0 ? h / envelopeArea : 0.0);
	out.Set ("source", catalog.GetString ("source"));
	return out;
}

double Insulation::EnvelopeArea (const Catalog& cat, const Json::Value& model)
{
	double a = 0.0;
	for (const Json::Value& c : model["composites"].AsArray ()) {
		const Composite* comp = cat.FindComposite (c.GetString ("code"));
		if (comp != nullptr && !comp->umaxKey.empty () && comp->boundary != BoundaryType::Heated) a += c.GetNumber ("area");
	}
	return a;
}

Json::Value Insulation::ToJson (const InsulationResult& r)
{
	Json::Value o = Json::Value::MakeObject ();
	o.Set ("code", r.code);
	o.Set ("targetU", r.targetU);
	o.Set ("currentU", r.currentU);
	o.Set ("area", r.area);
	o.Set ("layer", r.layer);
	o.Set ("currentMaterial", r.currentMaterial);
	o.Set ("currentThickness", r.currentThickness);
	Json::Value a = Json::Value::MakeArray ();
	for (const InsulationOption& x : r.options) {
		Json::Value v = Json::Value::MakeObject ();
		v.Set ("material", x.materialId);
		v.Set ("name", x.name);
		v.Set ("lambda", x.lambda);
		v.Set ("thickness", x.thickness);
		v.Set ("u", x.u);
		v.Set ("volume", x.volume);
		v.Set ("hasPrice", x.hasPrice);
		if (x.hasPrice) { v.Set ("priceCode", x.priceCode); v.Set ("priceM2", x.priceM2); v.Set ("cost", x.cost); }
		a.Push (v);
	}
	o.Set ("options", a);
	return o;
}

}	// namespace ARBS
