// =============================================================================
// ARBS Studio - Core : DynamicPlan.cpp
// =============================================================================
#include "DynamicPlan.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace ARBS {

namespace {

int EvalDuration (const Json::Value& d, const PlanParameters& p)
{
	if (d.IsNumber ()) return std::max (0, d.AsInt ());
	// { "base": 5, "perFloor": 4, "perBasement": 6, "per100m2": 1.5, "min": 2, "max": 60 }
	double v = d.GetNumber ("base", 1.0);
	v += d.GetNumber ("perFloor", 0.0) * std::max (0, p.floorsAbove);
	v += d.GetNumber ("perBasement", 0.0) * std::max (0, p.floorsBelow);
	v += d.GetNumber ("per100m2", 0.0) * p.grossArea / 100.0;
	int r = static_cast<int> (std::ceil (v - 1e-9));
	r = std::max (r, d.GetInt ("min", 0));
	if (d.Has ("max")) r = std::min (r, d.GetInt ("max"));
	return std::max (0, r);
}

bool Token (const std::string& c, const PlanParameters& p)
{
	if (c.empty ()) return true;
	if (c == "basement")   return p.floorsBelow > 0;
	if (c == "noBasement") return p.floorsBelow == 0;
	if (c == "multiStorey") return p.floorsAbove > 1;
	if (c[0] == '!') return !p.model.Has (c.substr (1));
	return p.model.Allows (c);
}

// "when": "x" ose ["x", "y"] (te gjitha duhet te plotesohen)
bool AllTokens (const Json::Value& w, const PlanParameters& p)
{
	if (w.IsString ()) return Token (w.AsString (), p);
	for (const Json::Value& x : w.AsArray ()) if (!Token (x.AsString (), p)) return false;
	return true;
}

bool Condition (const Json::Value& t, const PlanParameters& p)
{
	return AllTokens (t["when"], p);
}

// emri sipas modelit: "variants": [ { "if": ["facade:etics", "facade:vent"], "name": "..." }, ... ] (i pari qe vlen)
std::string VariantName (const Json::Value& t, const PlanParameters& p)
{
	for (const Json::Value& v : t["variants"].AsArray ()) {
		const Json::Value& cond = v["if"];
		bool ok = p.model.known;
		if (cond.IsString ()) ok = ok && (cond.AsString ()[0] == '!' ? !p.model.Has (cond.AsString ().substr (1)) : p.model.Has (cond.AsString ()));
		else for (const Json::Value& x : cond.AsArray ()) {
			const std::string c = x.AsString ();
			ok = ok && (!c.empty () && c[0] == '!' ? !p.model.Has (c.substr (1)) : p.model.Has (c));
		}
		if (ok) return v.GetString ("name");
	}
	return t.GetString ("name");
}

std::string Reason (const Json::Value& t, const PlanParameters& p)
{
	std::vector<std::string> conds;
	if (t["when"].IsString ()) conds.push_back (t["when"].AsString ());
	else for (const Json::Value& x : t["when"].AsArray ()) conds.push_back (x.AsString ());
	for (const std::string& c : conds) {
		if (Token (c, p)) continue;
		if (c == "basement" || c == "noBasement" || c == "multiStorey") return std::string ();	// parametra, jo modeli
		if (c == "stairs") return "modeli nuk ka shkall\xC3\xAB";
		if (c == "roof") return "modeli nuk ka kulm (kompozita KR/KP, element kulmi ose pllak\xC3\xAB e fundit)";
		if (c == "roof:pitched") return "modeli nuk ka kulm t\xC3\xAB pjerr\xC3\xABt";
		if (c == "roof:flat") return "modeli nuk ka kulm t\xC3\xAB rrafsh\xC3\xABt";
		if (c == "facade") return "modeli nuk ka mure t\xC3\xAB jasht\xC3\xABm";
		if (c == "openings") return "modeli nuk ka dyer/dritare";
		if (c == "doors") return "modeli nuk ka dyer";
		if (c == "windows") return "modeli nuk ka dritare";
		return "modeli nuk e p\xC3\xABrmban (" + c + ")";
	}
	return std::string ();
}

bool StartsWith (const std::string& s, const char* p) { return s.rfind (p, 0) == 0; }

}	// namespace

void DynamicPlan::ConfigureCalendar (KosovoCalendar& cal, const PlanParameters& p)
{
	cal.SetSaturdayWorking (p.saturdayWorking);
	cal.ClearNonWorkingRanges ();
	for (const DateRange& r : p.collectiveLeave)
		cal.AddNonWorkingRange (r);
	if (p.winterStopForWeatherTasks) {
		// periudha dimerore per 10 vite nga fillimi
		for (int y = p.start.y - 1; y <= p.start.y + 10; ++y) {
			DateRange r;
			r.from = Date (y, p.winterFromMonth, std::min (p.winterFromDay, DaysInMonth (y, p.winterFromMonth)));
			const int toYear = (p.winterToMonth < p.winterFromMonth) ? y + 1 : y;
			r.to = Date (toYear, p.winterToMonth, std::min (p.winterToDay, DaysInMonth (toYear, p.winterToMonth)));
			r.name = "Periudha dim\xC3\xABrore (punime t\xC3\xAB ndjeshme ndaj motit)";
			r.weatherOnly = true;
			cal.AddNonWorkingRange (r);
		}
	}
}

std::vector<PlanTask> DynamicPlan::FromTemplate (const Json::Value& tmpl, const PlanParameters& p)
{
	std::vector<PlanTask> tasks;
	std::map<std::string, bool> included;
	int groupNo = 0;
	for (const Json::Value& g : tmpl["groups"].AsArray ()) {
		++groupNo;
		int taskNo = 0;
		for (const Json::Value& t : g["tasks"].AsArray ()) {
			if (!Condition (t, p)) continue;
			++taskNo;
			PlanTask task;
			task.id = t.GetString ("id");
			task.wbs = std::to_string (groupNo) + "." + std::to_string (taskNo);
			task.group = g.GetString ("name");
			task.name = VariantName (t, p);
			task.duration = EvalDuration (t["duration"], p);
			task.weatherSensitive = t.GetBool ("weather", false);
			task.crew = t.GetString ("crew");
			task.notes = t.GetString ("notes");
			for (const Json::Value& l : t["after"].AsArray ()) {
				PlanLink link;
				if (l.IsString ()) {
					link.predecessor = l.AsString ();
				} else {
					link.predecessor = l.GetString ("id");
					link.type = l.GetString ("type", "FS");
					link.lag = l.GetInt ("lag", 0);
				}
				task.links.push_back (link);
			}
			included[task.id] = true;
			tasks.push_back (task);
		}
	}
	// largo varesite ndaj detyrave te perjashtuara (p.sh. bodrumi), trashego varesite e tyre
	std::map<std::string, std::vector<PlanLink>> removedLinks;
	for (const Json::Value& g : tmpl["groups"].AsArray ())
		for (const Json::Value& t : g["tasks"].AsArray ())
			if (!Condition (t, p))
				for (const Json::Value& l : t["after"].AsArray ())
					removedLinks[t.GetString ("id")].push_back ({ l.IsString () ? l.AsString () : l.GetString ("id"), "FS", 0 });

	for (PlanTask& task : tasks) {
		std::vector<PlanLink> fixedLinks;
		std::vector<PlanLink> queue = task.links;
		int guard = 0;
		while (!queue.empty () && ++guard < 1000) {
			PlanLink l = queue.back ();
			queue.pop_back ();
			if (included.count (l.predecessor) > 0) { fixedLinks.push_back (l); continue; }
			for (const PlanLink& inherited : removedLinks[l.predecessor])
				queue.push_back (inherited);
		}
		task.links = fixedLinks;
	}
	return tasks;
}

std::vector<PlanExclusion> DynamicPlan::Excluded (const Json::Value& tmpl, const PlanParameters& p)
{
	std::vector<PlanExclusion> out;
	std::set<std::string> seen;
	for (const Json::Value& g : tmpl["groups"].AsArray ())
		for (const Json::Value& t : g["tasks"].AsArray ())
			if (!Condition (t, p) && seen.insert (t.GetString ("id")).second) {
				const std::string why = Reason (t, p);
				if (!why.empty ()) out.push_back ({ t.GetString ("id"), t.GetString ("name"), why });
			}
	return out;
}

ModelFeatures ModelFeatures::FromModel (const Json::Value& model)
{
	ModelFeatures f;
	auto add = [&] (const char* k) { f.has.insert (k); };
	for (const Json::Value& c : model["composites"].AsArray ()) {
		if (c.GetNumber ("area", 1.0) <= 0.0) continue;
		const std::string code = c.GetString ("code");
		f.known = true;
		if (StartsWith (code, "MJ-")) { add ("facade"); add (code == "MJ-005" ? "facade:vent" : "facade:etics"); }
		else if (StartsWith (code, "KR-") || code == "KP-003") { add ("roof"); add ("roof:flat"); if (code == "KR-003") add ("roof:green"); }
		else if (StartsWith (code, "KP-")) { add ("roof"); add ("roof:pitched"); }
		else if (StartsWith (code, "MT-") || code == "TH-003") add ("basementWalls");
		else if (code == "DY-006") { add ("roof"); add ("roof:pitched"); }	// tavan nen nenkulm => kulm i pjerret mbi te
	}
	// kompozitat jo-ARBS: dihet vetem lloji i elementit
	for (const Json::Value& u : model["unknownComposites"].AsArray ()) {
		f.known = true;
		const std::string use = u.GetString ("usage");
		const bool any = use.empty () || use == "mixed";
		if (use == "wall" || any) add ("facade");
		if (use == "roof" || any) { add ("roof"); add ("roof:pitched"); }
	}
	const Json::Value& e = model["elements"];
	bool pitchedElem = false, topSlab = false, parapet = false;
	if (e.IsObject ()) {
		for (const auto& kv : e.AsObject ()) {
			const std::string& k = kv.first;
			if (!kv.second.IsNumber () || kv.second.AsNumber () <= 0.0) continue;
			if (StartsWith (k, "E:wall:")) { f.known = true; add ("facade"); }
			else if (k == "E:roof:a") { f.known = true; pitchedElem = true; }
			else if (StartsWith (k, "E:slab:conc:roof:")) { f.known = true; topSlab = true; }
			else if (StartsWith (k, "E:atika:")) { f.known = true; parapet = true; }
			else if (k == "E:stair:n") add ("stairs");
			else if (StartsWith (k, "E:slab:") || StartsWith (k, "E:column:") || StartsWith (k, "E:beam:")) f.known = true;
		}
	}
	if (pitchedElem) { add ("roof"); add ("roof:pitched"); }
	// pllaka e katit te fundit ose atika = kulm i rrafshet, kur s'ka kulm te pjerret
	if ((topSlab || parapet) && f.has.count ("roof:pitched") == 0) { add ("roof"); add ("roof:flat"); }
	for (const Json::Value& o : model["openings"].AsArray ()) {
		f.known = true;
		add ("openings");
		add (o.GetString ("kind") == "door" ? "doors" : "windows");
	}
	for (const Json::Value& m : model["misc"].AsArray ()) {
		(void) m;
		f.known = true;
	}
	return f;
}

Json::Value ModelFeatures::ToJson () const
{
	Json::Value o = Json::Value::MakeObject ();
	o.Set ("known", known);
	Json::Value a = Json::Value::MakeArray ();
	for (const std::string& h : has) a.Push (Json::Value (h));
	o.Set ("has", a);
	return o;
}

std::string DynamicPlan::BlockOf (const PlanTask& t)
{
	const size_t c = t.id.find (':');
	return c == std::string::npos ? std::string () : t.id.substr (0, c);
}

std::vector<PlanTask> DynamicPlan::FromTemplateMulti (const Json::Value& tmpl, const PlanParameters& common,
													  const std::vector<PlanBlock>& blocks, bool sharedFoundation, int offsetDays)
{
	std::map<std::string, bool> isCommon;
	std::vector<std::string> templateOrder;
	for (const Json::Value& g : tmpl["groups"].AsArray ())
		for (const Json::Value& t : g["tasks"].AsArray ()) {
			const std::string sc = t.GetString ("scope");
			isCommon[t.GetString ("id")] = sc == "common" || (sc == "foundation" && sharedFoundation);
			templateOrder.push_back (t.GetString ("id"));
		}

	std::vector<PlanTask> commonTasks;
	for (const PlanTask& t : FromTemplate (tmpl, common))
		if (isCommon[t.id]) commonTasks.push_back (t);
	std::map<std::string, bool> commonIds;
	for (const PlanTask& t : commonTasks) commonIds[t.id] = true;

	std::map<std::string, size_t> pos;
	for (size_t i = 0; i < templateOrder.size (); ++i) pos[templateOrder[i]] = i;
	size_t firstBlockPos = templateOrder.size ();
	for (size_t i = 0; i < templateOrder.size (); ++i) if (!isCommon[templateOrder[i]]) { firstBlockPos = i; break; }

	std::vector<PlanTask> head, tail, body;
	for (const PlanTask& t : commonTasks) (pos[t.id] < firstBlockPos ? head : tail).push_back (t);

	std::map<std::string, std::vector<std::string>> blockIdsByTemplate;
	for (size_t k = 0; k < blocks.size (); ++k) {
		const PlanBlock& bl = blocks[k];
		PlanParameters bp = common;
		bp.grossArea = bl.grossArea;
		bp.floorsAbove = bl.floorsAbove;
		bp.floorsBelow = sharedFoundation ? 0 : bl.floorsBelow;
		if (bl.hasModel) bp.model = bl.model;
		const std::vector<PlanTask> bt = FromTemplate (tmpl, bp);
		std::map<std::string, bool> own;
		for (const PlanTask& t : bt) if (!isCommon[t.id]) own[t.id] = true;
		std::string label = bl.code;
		if (!bl.name.empty () && bl.name != bl.code)
			label = bl.name.find (bl.code) != std::string::npos ? bl.name : bl.code + " (" + bl.name + ")";
		for (PlanTask t : bt) {
			if (isCommon[t.id]) continue;
			const std::string orig = t.id;
			std::vector<PlanLink> links;
			bool hasOwnPred = false;
			for (PlanLink l : t.links) {
				if (own.count (l.predecessor)) { l.predecessor = bl.code + ":" + l.predecessor; hasOwnPred = true; links.push_back (l); }
				else if (commonIds.count (l.predecessor)) links.push_back (l);
			}
			// blloku k fillon pas bllokut k-1 (zhvendosje ne dite pune)
			if (!hasOwnPred && k > 0) links.push_back ({ blocks[k - 1].code + ":" + orig, "SS", offsetDays });
			t.links = links;
			t.id = bl.code + ":" + orig;
			t.wbs = bl.code + "." + t.wbs;
			t.group = label + " \xE2\x80\x93 " + t.group;
			blockIdsByTemplate[orig].push_back (t.id);
			body.push_back (t);
		}
	}
	for (PlanTask& t : tail) {
		std::vector<PlanLink> links;
		for (const PlanLink& l : t.links) {
			if (commonIds.count (l.predecessor)) { links.push_back (l); continue; }
			for (const std::string& id : blockIdsByTemplate[l.predecessor]) links.push_back ({ id, l.type, l.lag });
		}
		t.links = links;
	}
	for (PlanTask& t : head) {
		std::vector<PlanLink> links;
		for (const PlanLink& l : t.links) if (commonIds.count (l.predecessor)) links.push_back (l);
		t.links = links;
	}
	std::vector<PlanTask> all = head;
	all.insert (all.end (), body.begin (), body.end ());
	all.insert (all.end (), tail.begin (), tail.end ());
	return all;
}

std::vector<PlanTask> DynamicPlan::FromJson (const Json::Value& arr)
{
	std::vector<PlanTask> tasks;
	for (const Json::Value& t : arr.AsArray ()) {
		PlanTask task;
		task.id = t.GetString ("id");
		task.wbs = t.GetString ("wbs");
		task.group = t.GetString ("group");
		task.name = t.GetString ("name");
		task.duration = std::max (0, t.GetInt ("duration", 1));
		task.weatherSensitive = t.GetBool ("weather", false);
		task.crew = t.GetString ("crew");
		task.notes = t.GetString ("notes");
		for (const Json::Value& l : t["links"].AsArray ())
			task.links.push_back ({ l.GetString ("id"), l.GetString ("type", "FS"), l.GetInt ("lag", 0) });
		tasks.push_back (task);
	}
	return tasks;
}

Json::Value DynamicPlan::ToJson (const std::vector<PlanTask>& tasks)
{
	Json::Value arr = Json::Value::MakeArray ();
	for (const PlanTask& t : tasks) {
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("id", t.id);
		o.Set ("wbs", t.wbs);
		o.Set ("group", t.group);
		o.Set ("name", t.name);
		o.Set ("duration", t.duration);
		o.Set ("weather", t.weatherSensitive);
		o.Set ("crew", t.crew);
		o.Set ("notes", t.notes);
		Json::Value links = Json::Value::MakeArray ();
		for (const PlanLink& l : t.links) {
			Json::Value lo = Json::Value::MakeObject ();
			lo.Set ("id", l.predecessor);
			lo.Set ("type", l.type);
			lo.Set ("lag", l.lag);
			links.Push (lo);
		}
		o.Set ("links", links);
		o.Set ("start", t.es.ToIso ());
		o.Set ("finish", t.ef.ToIso ());
		o.Set ("float", t.totalFloat);
		o.Set ("critical", t.critical);
		arr.Push (o);
	}
	return arr;
}

// Shton n dite pune (n mund te jete negative) duke filluar nga dita e punes d
static Date ShiftWorking (const KosovoCalendar& cal, const Date& d, int n, bool weather)
{
	Date x = d;
	if (n > 0) {
		for (int i = 0; i < n; ++i) x = cal.NextWorkingDay (x.AddDays (1), weather);
	} else if (n < 0) {
		for (int i = 0; i < -n; ++i) x = cal.PrevWorkingDay (x.AddDays (-1), weather);
	}
	return x;
}

std::string DynamicPlan::Schedule (std::vector<PlanTask>& tasks, const KosovoCalendar& cal, const Date& projectStart)
{
	std::map<std::string, size_t> index;
	for (size_t i = 0; i < tasks.size (); ++i) {
		if (tasks[i].id.empty ()) tasks[i].id = "T" + std::to_string (i + 1);
		index[tasks[i].id] = i;
	}

	// renditja topologjike (Kahn)
	std::vector<int> indeg (tasks.size (), 0);
	std::vector<std::vector<size_t>> succ (tasks.size ());
	for (size_t i = 0; i < tasks.size (); ++i) {
		for (const PlanLink& l : tasks[i].links) {
			auto it = index.find (l.predecessor);
			if (it == index.end ())
				return "Detyra \"" + tasks[i].name + "\" ka paraardh\xC3\xABs t\xC3\xAB panjohur: " + l.predecessor;
			succ[it->second].push_back (i);
			++indeg[i];
		}
	}
	std::vector<size_t> order;
	std::vector<size_t> ready;
	for (size_t i = 0; i < tasks.size (); ++i) if (indeg[i] == 0) ready.push_back (i);
	while (!ready.empty ()) {
		std::sort (ready.begin (), ready.end (), std::greater<size_t> ());
		size_t i = ready.back ();
		ready.pop_back ();
		order.push_back (i);
		for (size_t s : succ[i]) if (--indeg[s] == 0) ready.push_back (s);
	}
	if (order.size () != tasks.size ())
		return "Varesite e detyrave formojn\xC3\xAB nj\xC3\xAB cik\xC3\xABl (rrethor). Kontrolloni lidhjet.";

	// kalimi perpara
	for (size_t i : order) {
		PlanTask& t = tasks[i];
		Date es = cal.NextWorkingDay (projectStart, t.weatherSensitive);
		for (const PlanLink& l : t.links) {
			const PlanTask& p = tasks[index[l.predecessor]];
			Date candidate;
			if (l.type == "SS") {
				candidate = ShiftWorking (cal, cal.NextWorkingDay (p.es, t.weatherSensitive), l.lag, t.weatherSensitive);
			} else {	// FS
				const Date base = (p.duration == 0) ? p.ef.AddDays (-1) : p.ef;
				candidate = cal.StartAfter (base, 0, t.weatherSensitive);
				candidate = ShiftWorking (cal, candidate, l.lag, t.weatherSensitive);
			}
			if (es < candidate) es = candidate;
		}
		t.es = cal.NextWorkingDay (es, t.weatherSensitive);
		t.ef = (t.duration == 0) ? t.es : cal.FinishDate (t.es, t.duration, t.weatherSensitive);
		t.calendarDays = static_cast<int> (t.ef.ToDays () - t.es.ToDays () + 1);
	}

	// kalimi prapa (kalendari i pergjithshem) per rrugen kritike
	Date projectEnd = ProjectFinish (tasks);
	for (PlanTask& t : tasks) { t.lf = projectEnd; }
	for (auto it = order.rbegin (); it != order.rend (); ++it) {
		PlanTask& t = tasks[*it];
		Date lf = projectEnd;
		bool hasSucc = false;
		for (size_t s : succ[*it]) {
			const PlanTask& st = tasks[s];
			for (const PlanLink& l : st.links) {
				if (l.predecessor != t.id) continue;
				Date limit;
				if (l.type == "SS") {
					// LS(t) <= LS(s) - lag  =>  LF(t) = LS(t) + dur - 1
					Date ls = ShiftWorking (cal, st.ls, -l.lag, false);
					limit = (t.duration == 0) ? ls : ShiftWorking (cal, ls, t.duration - 1, false);
				} else {
					Date ls = ShiftWorking (cal, st.ls, -l.lag, false);
					limit = cal.PrevWorkingDay (ls.AddDays (-1), false);
					if (t.duration == 0) limit = ls;
				}
				if (!hasSucc || limit < lf) lf = limit;
				hasSucc = true;
			}
		}
		t.lf = lf;
		t.ls = (t.duration == 0) ? lf : ShiftWorking (cal, lf, -(t.duration - 1), false);
		const int fl = cal.CountWorkingDays (t.ef, t.lf, false) - 1;
		t.totalFloat = (t.lf < t.ef) ? 0 : std::max (0, fl);
		t.critical = t.totalFloat == 0;
	}
	return "";
}

Date DynamicPlan::ProjectFinish (const std::vector<PlanTask>& tasks)
{
	Date end;
	bool first = true;
	for (const PlanTask& t : tasks) {
		if (first || end < t.ef) end = t.ef;
		first = false;
	}
	return end;
}

}	// namespace ARBS
