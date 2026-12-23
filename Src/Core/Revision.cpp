// =============================================================================
// ARBS Studio - Core : Revision.cpp
// =============================================================================
#include "Revision.hpp"

#include <algorithm>
#include <map>

namespace ARBS {

std::vector<std::string> Revision::ChangedKeys (const Json::Value& a, const Json::Value& b)
{
	std::map<std::string, std::string> left, right;
	if (a.IsObject ()) for (const auto& kv : a.AsObject ()) left[kv.first] = kv.second.Dump ();
	if (b.IsObject ()) for (const auto& kv : b.AsObject ()) right[kv.first] = kv.second.Dump ();
	std::vector<std::string> keys;
	for (const auto& kv : left) {
		auto it = right.find (kv.first);
		if (it == right.end () || it->second != kv.second) keys.push_back (kv.first);
	}
	for (const auto& kv : right)
		if (left.find (kv.first) == left.end ()) keys.push_back (kv.first);
	std::sort (keys.begin (), keys.end ());
	return keys;
}

Json::Value Revision::Push (const Json::Value& historyIn, const std::string& kind, const Json::Value& before,
							const Json::Value& after, const std::string& reason, const std::string& author,
							const std::string& stamp)
{
	Json::Value history = historyIn.IsObject () ? historyIn : Json::Value::MakeObject ();
	if (!history["entries"].IsArray ()) history.Set ("entries", Json::Value::MakeArray ());
	history.Set ("version", kSchema);

	// gjendja e pare bosh nuk eshte version per t'u rikthyer
	const bool emptyBefore = !before.IsObject () || before.AsObject ().empty ();
	if (emptyBefore || Same (before, after)) return history;

	int next = history.GetInt ("next", 1);
	for (const Json::Value& e : history["entries"].AsArray ()) next = std::max (next, e.GetInt ("id") + 1);

	Json::Value keys = Json::Value::MakeArray ();
	for (const std::string& k : ChangedKeys (before, after)) keys.Push (Json::Value (k));

	Json::Value e = Json::Value::MakeObject ();
	e.Set ("id", next);
	e.Set ("kind", kind);
	e.Set ("date", stamp);
	e.Set ("author", author);
	e.Set ("reason", reason);
	e.Set ("keys", keys);
	e.Set ("data", before);

	// renditja: me i riu i pari; kufiri per cdo lloj
	Json::Value entries = Json::Value::MakeArray ();
	entries.Push (e);
	size_t sameKind = 1;
	for (const Json::Value& old : history["entries"].AsArray ()) {
		if (old.GetString ("kind") == kind) {
			if (sameKind >= kLimitPerKind) continue;
			++sameKind;
		}
		entries.Push (old);
	}
	history.Set ("entries", entries);
	history.Set ("next", next + 1);
	return history;
}

Json::Value Revision::List (const Json::Value& history, const std::string& kind)
{
	Json::Value out = Json::Value::MakeArray ();
	for (const Json::Value& e : history["entries"].AsArray ()) {
		if (!kind.empty () && e.GetString ("kind") != kind) continue;
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("id", e.GetInt ("id"));
		o.Set ("kind", e.GetString ("kind"));
		o.Set ("date", e.GetString ("date"));
		o.Set ("author", e.GetString ("author"));
		o.Set ("reason", e.GetString ("reason"));
		o.Set ("keys", e["keys"]);
		out.Push (o);
	}
	return out;
}

const Json::Value* Revision::Find (const Json::Value& history, int id)
{
	for (const Json::Value& e : history["entries"].AsArray ())
		if (e.GetInt ("id") == id) return &e;
	return nullptr;
}

}	// namespace ARBS
