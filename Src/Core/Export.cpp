// =============================================================================
// ARBS Studio - Core : Export.cpp  (HTML -> PDF / DOCX)
// =============================================================================
#include "Export.hpp"
#include "Xlsx.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>

namespace ARBS {
namespace Export {

namespace {

// ----------------------------------------------------------------------------- UTF-8
std::vector<uint32_t> Decode (const std::string& s)
{
	std::vector<uint32_t> out;
	for (size_t i = 0; i < s.size ();) {
		const unsigned char c = static_cast<unsigned char> (s[i]);
		uint32_t cp = c;
		int n = 0;
		if (c >= 0xF0) { cp = c & 0x07; n = 3; } else if (c >= 0xE0) { cp = c & 0x0F; n = 2; } else if (c >= 0xC0) { cp = c & 0x1F; n = 1; }
		++i;
		for (int k = 0; k < n && i < s.size (); ++k, ++i) cp = (cp << 6) | (static_cast<unsigned char> (s[i]) & 0x3F);
		out.push_back (cp);
	}
	return out;
}

void Utf8 (std::string& o, uint32_t cp)
{
	if (cp < 0x80) o += static_cast<char> (cp);
	else if (cp < 0x800) { o += static_cast<char> (0xC0 | (cp >> 6)); o += static_cast<char> (0x80 | (cp & 0x3F)); }
	else if (cp < 0x10000) { o += static_cast<char> (0xE0 | (cp >> 12)); o += static_cast<char> (0x80 | ((cp >> 6) & 0x3F)); o += static_cast<char> (0x80 | (cp & 0x3F)); }
	else { o += static_cast<char> (0xF0 | (cp >> 18)); o += static_cast<char> (0x80 | ((cp >> 12) & 0x3F)); o += static_cast<char> (0x80 | ((cp >> 6) & 0x3F)); o += static_cast<char> (0x80 | (cp & 0x3F)); }
}

std::string Entities (const std::string& s)
{
	std::string o;
	for (size_t i = 0; i < s.size (); ++i) {
		if (s[i] != '&') { o += s[i]; continue; }
		const size_t e = s.find (';', i);
		if (e == std::string::npos || e - i > 10) { o += '&'; continue; }
		const std::string n = s.substr (i + 1, e - i - 1);
		uint32_t cp = 0;
		if (n == "amp") cp = '&'; else if (n == "lt") cp = '<'; else if (n == "gt") cp = '>'; else if (n == "quot") cp = '"'; else if (n == "apos" || n == "#39") cp = '\'';
		else if (n == "nbsp") cp = 0xA0; else if (!n.empty () && n[0] == '#') cp = static_cast<uint32_t> (n.size () > 1 && (n[1] == 'x' || n[1] == 'X') ? std::strtoul (n.c_str () + 2, nullptr, 16) : std::strtoul (n.c_str () + 1, nullptr, 10));
		if (cp == 0) { o += '&'; continue; }
		Utf8 (o, cp);
		i = e;
	}
	return o;
}


struct Tag {
	std::string name;
	bool close = false, self = false;
	std::map<std::string, std::string> attr;
	bool HasClass (const char* c) const {
		auto it = attr.find ("class");
		if (it == attr.end ()) return false;
		std::istringstream in (it->second);
		std::string w;
		while (in >> w) if (w == c) return true;
		return false;
	}
};

Tag ParseTag (const std::string& t)
{
	Tag tag;
	size_t i = 0;
	if (i < t.size () && t[i] == '/') { tag.close = true; ++i; }
	while (i < t.size () && !std::isspace (static_cast<unsigned char> (t[i])) && t[i] != '/' && t[i] != '>') tag.name += static_cast<char> (std::tolower (static_cast<unsigned char> (t[i++])));
	while (i < t.size ()) {
		while (i < t.size () && std::isspace (static_cast<unsigned char> (t[i]))) ++i;
		if (i >= t.size ()) break;
		if (t[i] == '/') { tag.self = true; ++i; continue; }
		std::string k;
		while (i < t.size () && t[i] != '=' && !std::isspace (static_cast<unsigned char> (t[i])) && t[i] != '/') k += static_cast<char> (std::tolower (static_cast<unsigned char> (t[i++])));
		std::string v;
		if (i < t.size () && t[i] == '=') {
			++i;
			if (i < t.size () && (t[i] == '"' || t[i] == '\'')) {
				const char q = t[i++];
				while (i < t.size () && t[i] != q) v += t[i++];
				++i;
			} else while (i < t.size () && !std::isspace (static_cast<unsigned char> (t[i]))) v += t[i++];
		}
		if (!k.empty ()) tag.attr[k] = Entities (v);
	}
	return tag;
}

unsigned ParseColor (const std::string& s, unsigned def, bool* none = nullptr)
{
	if (none) *none = false;
	if (s.empty ()) return def;
	if (s == "none" || s == "transparent") { if (none) *none = true; return def; }
	if (s[0] == '#') {
		if (s.size () == 4) { const unsigned v = static_cast<unsigned> (std::strtoul (s.c_str () + 1, nullptr, 16)); return ((v >> 8 & 0xF) * 17) << 16 | ((v >> 4 & 0xF) * 17) << 8 | (v & 0xF) * 17; }
		return static_cast<unsigned> (std::strtoul (s.c_str () + 1, nullptr, 16));
	}
	if (s == "white") return 0xFFFFFF;
	if (s == "black") return 0;
	if (s == "red") return 0xFF0000;
	return def;
}

}	// namespace

// ============================================================================= Parse
Doc Parse (const std::string& html)
{
	Doc doc;
	struct Fmt { std::string tag; bool bold, small, sub, sup; unsigned color; };
	std::vector<Fmt> fmt;
	auto cur = [&] () -> Run { Run r; for (const Fmt& f : fmt) { r.bold = r.bold || f.bold; r.small = r.small || f.small; r.sub = r.sub || f.sub; r.sup = r.sup || f.sup; if (f.color) r.color = f.color; } return r; };
	std::vector<Run> para;
	int heading = 0;
	bool noteBlock = false;
	bool inTable = false, inCell = false, inList = false, inItem = false, sumRow = false;
	int tableDepth = 0;
	Block table, list;
	std::vector<Run>* target = &para;
	auto flush = [&] () {
		// para: hiq hapesirat anesore
		while (!para.empty () && !para.front ().lineBreak && para.front ().text.find_first_not_of (" ") == std::string::npos) para.erase (para.begin ());
		if (!para.empty ()) { size_t p = para.front ().text.find_first_not_of (' '); if (p != std::string::npos) para.front ().text.erase (0, p); }
		bool any = false;
		for (const Run& r : para) if (!r.text.empty () && r.text.find_first_not_of (" \xC2\xA0") != std::string::npos) any = true;
		if (any) {
			Block b;
			b.kind = heading ? Block::Heading : Block::Para;
			b.level = heading;
			b.note = noteBlock;
			b.runs = para;
			doc.blocks.push_back (b);
		}
		para.clear ();
	};
	auto addText = [&] (const std::string& raw) {
		if (target == nullptr) return;
		std::string t;
		bool sp = false;
		for (char c : Entities (raw)) {
			if (c == '\n' || c == '\r' || c == '\t' || c == ' ') { if (!sp) t += ' '; sp = true; }
			else { t += c; sp = false; }
		}
		if (t.empty ()) return;
		if (t == " " && (target->empty () || target->back ().lineBreak)) return;
		Run r = cur ();
		r.text = t;
		if (!target->empty () && !target->back ().lineBreak && target->back ().bold == r.bold && target->back ().small == r.small && target->back ().sub == r.sub && target->back ().sup == r.sup && target->back ().color == r.color)
			target->back ().text += t;
		else target->push_back (r);
	};
	size_t i = 0;
	const size_t bodyAt = html.find ("<body");
	if (const size_t t0 = html.find ("<title>"); t0 != std::string::npos) {
		const size_t t1 = html.find ("</title>", t0);
		if (t1 != std::string::npos) doc.title = Entities (html.substr (t0 + 7, t1 - t0 - 7));
	}
	if (bodyAt != std::string::npos) {
		i = bodyAt;
		const size_t e = html.find ('>', bodyAt);
		const Tag bt = ParseTag (html.substr (bodyAt + 1, e - bodyAt - 1));
		doc.landscape = bt.HasClass ("page-land");
		i = e + 1;
	}
	while (i < html.size ()) {
		if (html[i] != '<') {
			const size_t n = html.find ('<', i);
			addText (html.substr (i, (n == std::string::npos ? html.size () : n) - i));
			i = n == std::string::npos ? html.size () : n;
			continue;
		}
		if (html.compare (i, 4, "<!--") == 0) { const size_t e = html.find ("-->", i); i = e == std::string::npos ? html.size () : e + 3; continue; }
		if (html.compare (i, 4, "<svg") == 0) {
			const size_t e = html.find ("</svg>", i);
			const std::string svg = html.substr (i, (e == std::string::npos ? html.size () : e + 6) - i);
			i = e == std::string::npos ? html.size () : e + 6;
			if (inCell) continue;
			flush ();
			Block b;
			b.kind = Block::Svg;
			b.svg = svg;
			doc.blocks.push_back (b);
			continue;
		}
		const size_t e = html.find ('>', i);
		if (e == std::string::npos) break;
		const Tag t = ParseTag (html.substr (i + 1, e - i - 1));
		i = e + 1;
		const std::string& n = t.name;
		if (n == "style" || n == "script" || n == "head") { if (!t.close) { const size_t c = html.find ("</" + n, i); i = c == std::string::npos ? html.size () : html.find ('>', c) + 1; } continue; }
		if (n == "br") { if (target) { Run r = cur (); r.lineBreak = true; target->push_back (r); } continue; }
		if (n == "img" || n == "meta" || n == "link") continue;
		const bool inl = n == "b" || n == "strong" || n == "span" || n == "sub" || n == "sup" || n == "small" || n == "i" || n == "em" || n == "a";
		if (inl) {
			if (t.close) { for (size_t k = fmt.size (); k-- > 0;) if (fmt[k].tag == n) { fmt.erase (fmt.begin () + static_cast<long> (k)); break; } continue; }
			Fmt f { n, n == "b" || n == "strong", n == "small" || t.HasClass ("note"), n == "sub", n == "sup", 0 };
			if (t.HasClass ("note")) f.color = 0x5c6b79;
			if (t.HasClass ("ok")) { f.color = 0x135027; f.bold = true; }
			if (t.HasClass ("ko")) { f.color = 0xb3261e; f.bold = true; }
			if (t.HasClass ("warn")) f.color = 0x9a6a00;
			if (!t.self) fmt.push_back (f);
			// elementet inline njeri pas tjetrit (p.sh. legjenda): ndaji me hapesire
			if (n == "span" && target && !target->empty () && !target->back ().lineBreak && !target->back ().text.empty () && target->back ().text.back () != ' ') {
				Run sp = cur ();
				sp.text = " ";
				target->push_back (sp);
			}
			continue;
		}
		if (n == "table") {
			if (t.close) { if (--tableDepth == 0) { inTable = false; if (!table.rows.empty ()) doc.blocks.push_back (table); target = &para; } continue; }
			if (tableDepth++ > 0) continue;	// tabelat e mbivendosura: permbajtja shkon ne qelizen e jashtme
			flush ();
			table = Block ();
			table.kind = Block::Table;
			inTable = true;
			target = nullptr;
			continue;
		}
		if (inTable && tableDepth == 1) {
			if (n == "tr") { if (!t.close) { table.rows.emplace_back (); sumRow = t.HasClass ("sum") || t.HasClass ("sub"); } continue; }
			if (n == "td" || n == "th") {
				if (t.close) { inCell = false; target = nullptr; fmt.erase (std::remove_if (fmt.begin (), fmt.end (), [] (const Fmt& f) { return f.tag == "#cell"; }), fmt.end ()); continue; }
				if (table.rows.empty ()) table.rows.emplace_back ();
				Cell c;
				c.header = n == "th";
				c.number = t.HasClass ("n") || t.HasClass ("r") || t.HasClass ("money");
				c.center = t.HasClass ("c");
				auto cs = t.attr.find ("colspan");
				if (cs != t.attr.end ()) c.colspan = std::max (1, std::atoi (cs->second.c_str ()));
				if (c.header) c.bg = 0xe6efe8;
				if (sumRow) c.bg = 0xf1f4f6;
				table.rows.back ().push_back (c);
				inCell = true;
				target = &table.rows.back ().back ().runs;
				fmt.push_back ({ "#cell", c.header || sumRow, t.HasClass ("k"), false, false, t.HasClass ("k") ? 0x5c6b79u : 0u });
				continue;
			}
			continue;
		}
		if (inTable) continue;
		if (n == "ul" || n == "ol") {
			if (t.close) { inList = false; if (!list.items.empty ()) doc.blocks.push_back (list); target = &para; continue; }
			flush ();
			list = Block ();
			list.kind = Block::List;
			list.ordered = n == "ol";
			inList = true;
			target = nullptr;
			continue;
		}
		if (n == "li" && inList) {
			if (t.close) { inItem = false; target = nullptr; continue; }
			list.items.emplace_back ();
			inItem = true;
			target = &list.items.back ();
			continue;
		}
		if (n == "h1" || n == "h2" || n == "h3" || n == "h4") {
			flush ();
			if (!t.close) { heading = n[1] - '0'; fmt.push_back ({ "#h", true, false, false, false, n == "h1" ? 0x002142u : 0x135027u }); }
			else { flush (); heading = 0; fmt.erase (std::remove_if (fmt.begin (), fmt.end (), [] (const Fmt& f) { return f.tag == "#h"; }), fmt.end ()); }
			continue;
		}
		if (n == "p" || n == "div") {
			flush ();
			if (!t.close) { noteBlock = t.HasClass ("note"); if (noteBlock) fmt.push_back ({ "#p", false, true, false, false, 0x5c6b79 }); }
			else { noteBlock = false; fmt.erase (std::remove_if (fmt.begin (), fmt.end (), [] (const Fmt& f) { return f.tag == "#p"; }), fmt.end ()); }
			continue;
		}
		(void) inItem;
	}
	flush ();
	return doc;
}

// ============================================================================= PDF
namespace {

const int kHelv[95] = { 278, 278, 355, 556, 556, 889, 667, 191, 333, 333, 389, 584, 278, 333, 278, 278, 556, 556, 556, 556, 556, 556, 556, 556, 556, 556,
	278, 278, 584, 584, 584, 556, 1015, 667, 667, 722, 722, 667, 611, 778, 722, 278, 500, 667, 556, 833, 722, 778, 667, 778, 722, 667, 611, 722, 667, 944,
	667, 667, 611, 278, 278, 278, 469, 556, 333, 556, 556, 500, 556, 556, 278, 556, 556, 222, 222, 500, 222, 833, 556, 556, 556, 556, 333, 500, 278, 556,
	500, 722, 500, 500, 500, 334, 260, 334, 584 };
const int kHelvB[95] = { 278, 333, 474, 556, 556, 889, 722, 238, 333, 333, 389, 584, 278, 333, 278, 278, 556, 556, 556, 556, 556, 556, 556, 556, 556, 556,
	333, 333, 584, 584, 584, 611, 975, 722, 722, 722, 722, 667, 611, 778, 722, 278, 556, 722, 611, 833, 722, 778, 667, 778, 722, 667, 611, 722, 667, 944,
	667, 667, 611, 333, 278, 333, 584, 556, 333, 556, 611, 556, 611, 556, 333, 611, 611, 278, 278, 556, 278, 889, 611, 611, 611, 611, 389, 556, 333, 611,
	556, 778, 556, 556, 500, 389, 280, 389, 584 };

// font: 0 = Helvetica, 1 = Helvetica-Bold, 2 = Symbol
struct Glyph { int font; unsigned char code; int width; };

Glyph Map (uint32_t cp, bool bold)
{
	const int f = bold ? 1 : 0;
	const int* w = bold ? kHelvB : kHelv;
	if (cp >= 32 && cp < 127) return { f, static_cast<unsigned char> (cp), w[cp - 32] };
	static const std::map<uint32_t, std::pair<unsigned char, int>> win = {
		{ 0x20AC, { 0x80, 556 } }, { 0x201A, { 0x82, 222 } }, { 0x201E, { 0x84, 333 } }, { 0x2026, { 0x85, 1000 } }, { 0x2018, { 0x91, 222 } }, { 0x2019, { 0x92, 222 } },
		{ 0x201C, { 0x93, 333 } }, { 0x201D, { 0x94, 333 } }, { 0x2022, { 0x95, 350 } }, { 0x25CF, { 0x95, 350 } }, { 0x2013, { 0x96, 556 } }, { 0x2014, { 0x97, 1000 } }, { 0x2122, { 0x99, 1000 } } };
	auto it = win.find (cp);
	if (it != win.end ()) return { f, it->second.first, it->second.second };
	if (cp >= 0xA0 && cp <= 0xFF) {
		static const char* base = "                                AAAAAA CEEEEIIIIDNOOOOO OUUUUYPsaaaaaa ceeeeiiiidnooooo ouuuuypy";
		int width = 556;
		const char b = base[cp - 0xA0];
		if (b != ' ') width = w[b - 32];
		if (cp == 0xA0) width = 278;
		if (cp == 0xB0) width = 400;
		if (cp == 0xB2 || cp == 0xB3) width = 333;
		if (cp == 0xB7) width = 278;
		if (cp == 0xC6) width = 1000;
		if (cp == 0xE6) width = 889;
		if (cp == 0xD7 || cp == 0xF7) width = 584;
		if (cp == 0xDF) width = 611;
		return { f, static_cast<unsigned char> (cp), width };
	}
	// Symbol: shkronjat greke dhe shenjat matematikore
	static const std::map<uint32_t, std::pair<unsigned char, int>> sym = {
		{ 0x3B1, { 'a', 631 } }, { 0x3B2, { 'b', 549 } }, { 0x3B3, { 'g', 411 } }, { 0x3B4, { 'd', 494 } }, { 0x3B5, { 'e', 439 } }, { 0x3B7, { 'h', 603 } }, { 0x3B8, { 'q', 521 } },
		{ 0x3BB, { 'l', 549 } }, { 0x3BC, { 'm', 576 } }, { 0x3BD, { 'n', 521 } }, { 0x3C0, { 'p', 549 } }, { 0x3C1, { 'r', 549 } }, { 0x3C3, { 's', 603 } }, { 0x3C4, { 't', 439 } },
		{ 0x3C6, { 'f', 521 } }, { 0x3C7, { 'c', 549 } }, { 0x3C8, { 'y', 686 } }, { 0x3C9, { 'w', 686 } }, { 0x394, { 'D', 612 } }, { 0x3A3, { 'S', 592 } }, { 0x3A8, { 'Y', 795 } },
		{ 0x3A6, { 'F', 763 } }, { 0x398, { 'Q', 741 } }, { 0x2264, { 0xA3, 549 } }, { 0x2265, { 0xB3, 549 } }, { 0x2192, { 0xAE, 987 } }, { 0x2190, { 0xAC, 987 } },
		{ 0x2248, { 0xBB, 549 } }, { 0x2260, { 0xB9, 549 } }, { 0x221E, { 0xA5, 713 } }, { 0x2211, { 0xE5, 713 } }, { 0x00B5, { 'm', 576 } } };
	auto s = sym.find (cp);
	if (s != sym.end ()) return { 2, s->second.first, s->second.second };
	if (cp == 0x2715 || cp == 0x2716) return { f, 'x', 500 };
	if (cp == 0x25B2 || cp == 0x25BE || cp == 0x25B8 || cp == 0x25BC) return { f, '>', 584 };
	return { f, '?', 556 };
}

double Width (const std::string& text, bool bold, double size)
{
	double w = 0.0;
	for (uint32_t cp : Decode (text)) w += Map (cp, bold).width;
	return w * size / 1000.0;
}

std::string Rgb (unsigned c, const char* op)
{
	char b[48];
	std::snprintf (b, sizeof (b), "%.3f %.3f %.3f %s\n", ((c >> 16) & 0xFF) / 255.0, ((c >> 8) & 0xFF) / 255.0, (c & 0xFF) / 255.0, op);
	return b;
}

std::string Fx (double v) { char b[32]; std::snprintf (b, sizeof (b), "%.2f", v); return b; }

// teksti si vargje PDF sipas fontit
std::string TextOps (const std::string& text, bool bold, double size, double x, double y, unsigned color)
{
	std::string o = "BT\n" + Rgb (color, "rg");
	o += Fx (x) + " " + Fx (y) + " Td\n";
	int font = -1;
	std::string buf;
	auto emit = [&] () {
		if (buf.empty ()) return;
		o += "/F" + std::to_string (font + 1) + " " + Fx (size) + " Tf (" + buf + ") Tj\n";
		buf.clear ();
	};
	for (uint32_t cp : Decode (text)) {
		const Glyph g = Map (cp, bold);
		if (g.font != font) { emit (); font = g.font; }
		const unsigned char c = g.code;
		if (c == '(' || c == ')' || c == '\\') { buf += '\\'; buf += static_cast<char> (c); }
		else if (c < 32 || c > 126) { char e[8]; std::snprintf (e, sizeof (e), "\\%03o", c); buf += e; }
		else buf += static_cast<char> (c);
	}
	emit ();
	o += "ET\n";
	return o;
}

struct Word { std::vector<std::pair<std::string, const Run*>> segs; double w = 0.0; bool space = false; bool br = false; };

double RunSize (const Run& r, double base) { return base * (r.small ? 0.88 : 1.0) * ((r.sub || r.sup) ? 0.7 : 1.0); }

std::vector<Word> Words (const std::vector<Run>& runs, double base)
{
	std::vector<Word> out;
	Word cur;
	bool pendingSpace = false;
	auto push = [&] () { if (!cur.segs.empty ()) { out.push_back (cur); } cur = Word (); };
	for (const Run& r : runs) {
		if (r.lineBreak) { push (); Word br; br.br = true; out.push_back (br); pendingSpace = false; continue; }
		const double sz = RunSize (r, base);
		std::string seg;
		auto add = [&] () { if (seg.empty ()) return; if (cur.segs.empty ()) cur.space = pendingSpace; cur.segs.push_back ({ seg, &r }); cur.w += Width (seg, r.bold, sz); pendingSpace = false; seg.clear (); };
		for (char c : r.text) {
			if (c == ' ') { add (); push (); pendingSpace = true; }
			else seg += c;
		}
		add ();
	}
	push ();
	return out;
}

struct Line { std::vector<const Word*> words; double w = 0.0; };

std::vector<Line> Wrap (const std::vector<Word>& words, double maxW, double base)
{
	std::vector<Line> lines (1);
	const double sp = 278.0 * base / 1000.0;
	for (const Word& w : words) {
		if (w.br) { lines.emplace_back (); continue; }
		Line& l = lines.back ();
		const double add = (l.words.empty () ? 0.0 : (w.space ? sp : 0.0)) + w.w;
		if (!l.words.empty () && l.w + add > maxW) { lines.emplace_back (); lines.back ().words.push_back (&w); lines.back ().w = w.w; continue; }
		l.words.push_back (&w);
		l.w += add;
	}
	if (lines.size () > 1 && lines.back ().words.empty ()) lines.pop_back ();
	return lines;
}

std::string DrawLine (const Line& l, double x, double y, double base)
{
	std::string o;
	const double sp = 278.0 * base / 1000.0;
	bool first = true;
	for (const Word* w : l.words) {
		if (!first && w->space) x += sp;
		first = false;
		for (const auto& s : w->segs) {
			const double sz = RunSize (*s.second, base);
			const double dy = s.second->sub ? -2.0 : (s.second->sup ? 3.0 : 0.0);
			o += TextOps (s.first, s.second->bold, sz, x, y + dy, s.second->color);
			x += Width (s.first, s.second->bold, sz);
		}
	}
	return o;
}

// ---- SVG -> PDF
struct SvgCtx { double ox, oy, s; std::string o; };

double Num (const std::map<std::string, std::string>& a, const char* k, double def = 0.0)
{
	auto it = a.find (k);
	if (it == a.end () || it->second.empty ()) return def;
	return std::atof (it->second.c_str ());
}

std::string Attr (const std::map<std::string, std::string>& a, const char* k)
{
	auto it = a.find (k);
	return it == a.end () ? std::string () : it->second;
}

unsigned Blend (unsigned c, double op)
{
	if (op >= 0.999) return c;
	auto ch = [&] (int sh) { const double v = ((c >> sh) & 0xFF) * op + 255.0 * (1.0 - op); return static_cast<unsigned> (std::lround (v)) << sh; };
	return ch (16) | ch (8) | ch (0);
}

void PaintOps (SvgCtx& c, const std::map<std::string, std::string>& a, const std::string& path, bool closed, bool fillDefault)
{
	bool fillNone = false, strokeNone = true;
	std::string fs = Attr (a, "fill");
	unsigned fill = ParseColor (fs, 0, &fillNone);
	if (fs.empty ()) fillNone = !fillDefault;
	const std::string ss = Attr (a, "stroke");
	unsigned stroke = 0;
	if (!ss.empty ()) stroke = ParseColor (ss, 0, &strokeNone);
	const double fo = Num (a, "fill-opacity", Num (a, "opacity", 1.0));
	fill = Blend (fill, fo);
	if (!strokeNone) stroke = Blend (stroke, Num (a, "stroke-opacity", 1.0));
	const double sw = Num (a, "stroke-width", 1.0) * c.s;
	std::string o = "q\n";
	if (!fillNone && closed) o += Rgb (fill, "rg");
	if (!strokeNone) {
		o += Rgb (stroke, "RG") + Fx (std::max (0.1, sw)) + " w\n";
		const std::string da = Attr (a, "stroke-dasharray");
		if (!da.empty ()) {
			std::istringstream in (da);
			std::string v, list;
			while (std::getline (in, v, ' ')) if (!v.empty ()) list += Fx (std::atof (v.c_str ()) * c.s) + " ";
			o += "[" + list + "] 0 d\n";
		}
	}
	o += path;
	if (!fillNone && closed && !strokeNone) o += "B\n";
	else if (!fillNone && closed) o += "f\n";
	else if (!strokeNone) o += closed ? "s\n" : "S\n";
	else o += "n\n";
	o += "Q\n";
	c.o += o;
}

std::string P (SvgCtx& c, double x, double y) { return Fx (c.ox + x * c.s) + " " + Fx (c.oy - y * c.s); }

void Svg (SvgCtx& c, const std::string& svg)
{
	double svgW = 0.0;
	{
		const size_t e = svg.find ('>');
		const Tag t = ParseTag (svg.substr (1, e - 1));
		svgW = Num (t.attr, "width", 600);
	}
	size_t i = svg.find ('>') + 1;
	while (i < svg.size ()) {
		const size_t lt = svg.find ('<', i);
		if (lt == std::string::npos) break;
		const size_t gt = svg.find ('>', lt);
		if (gt == std::string::npos) break;
		const Tag t = ParseTag (svg.substr (lt + 1, gt - lt - 1));
		i = gt + 1;
		if (t.close) continue;
		const auto& a = t.attr;
		const std::string& n = t.name;
		if (n == "rect") {
			const std::string ws = Attr (a, "width");
			const double w = ws.find ('%') != std::string::npos ? svgW : Num (a, "width"), h = Attr (a, "height").find ('%') != std::string::npos ? 1e9 : Num (a, "height");
			if (h > 1e8) continue;	// sfondi 100%
			const double x = Num (a, "x"), y = Num (a, "y");
			PaintOps (c, a, Fx (c.ox + x * c.s) + " " + Fx (c.oy - (y + h) * c.s) + " " + Fx (w * c.s) + " " + Fx (h * c.s) + " re\n", true, true);
		} else if (n == "line") {
			PaintOps (c, a, P (c, Num (a, "x1"), Num (a, "y1")) + " m " + P (c, Num (a, "x2"), Num (a, "y2")) + " l\n", false, false);
		} else if (n == "polyline" || n == "polygon") {
			std::string pts = Attr (a, "points");
			for (char& ch : pts) if (ch == ',') ch = ' ';
			std::istringstream in (pts);
			double x, y;
			std::string path;
			bool first = true;
			while (in >> x >> y) { path += P (c, x, y) + (first ? " m " : " l "); first = false; }
			if (n == "polygon") path += "h ";
			PaintOps (c, a, path + "\n", n == "polygon", n == "polygon");
		} else if (n == "circle") {
			const double cx = Num (a, "cx"), cy = Num (a, "cy"), r = Num (a, "r"), k = 0.5523 * r;
			std::string p = P (c, cx + r, cy) + " m ";
			p += P (c, cx + r, cy - k) + " " + P (c, cx + k, cy - r) + " " + P (c, cx, cy - r) + " c ";
			p += P (c, cx - k, cy - r) + " " + P (c, cx - r, cy - k) + " " + P (c, cx - r, cy) + " c ";
			p += P (c, cx - r, cy + k) + " " + P (c, cx - k, cy + r) + " " + P (c, cx, cy + r) + " c ";
			p += P (c, cx + k, cy + r) + " " + P (c, cx + r, cy + k) + " " + P (c, cx + r, cy) + " c h\n";
			PaintOps (c, a, p, true, true);
		} else if (n == "path") {
			const std::string d = Attr (a, "d");
			std::string path;
			double x = 0, y = 0, sx = 0, sy = 0;
			char cmd = 'M';
			size_t k = 0;
			auto num = [&] (double& v) -> bool {
				while (k < d.size () && (d[k] == ' ' || d[k] == ',')) ++k;
				if (k >= d.size () || !(std::isdigit (static_cast<unsigned char> (d[k])) || d[k] == '-' || d[k] == '.' || d[k] == '+')) return false;
				char* end = nullptr;
				v = std::strtod (d.c_str () + k, &end);
				k = static_cast<size_t> (end - d.c_str ());
				return true;
			};
			bool closed = false;
			while (k < d.size ()) {
				while (k < d.size () && (d[k] == ' ' || d[k] == ',')) ++k;
				if (k >= d.size ()) break;
				if (std::isalpha (static_cast<unsigned char> (d[k]))) cmd = d[k++];
				const bool rel = std::islower (static_cast<unsigned char> (cmd));
				const char C = static_cast<char> (std::toupper (static_cast<unsigned char> (cmd)));
				double v[7];
				int need = C == 'M' || C == 'L' || C == 'T' ? 2 : (C == 'H' || C == 'V' ? 1 : (C == 'C' ? 6 : (C == 'S' || C == 'Q' ? 4 : (C == 'A' ? 7 : 0))));
				if (C == 'Z') { path += "h "; closed = true; x = sx; y = sy; continue; }
				int got = 0;
				for (; got < need; ++got) if (!num (v[got])) break;
				if (got < need) { ++k; continue; }
				double nx = x, ny = y;
				if (C == 'H') nx = rel ? x + v[0] : v[0];
				else if (C == 'V') ny = rel ? y + v[0] : v[0];
				else { nx = rel ? x + v[need - 2] : v[need - 2]; ny = rel ? y + v[need - 1] : v[need - 1]; }
				if (C == 'M') { path += P (c, nx, ny) + " m "; sx = nx; sy = ny; cmd = rel ? 'l' : 'L'; }
				else path += P (c, nx, ny) + " l ";
				x = nx; y = ny;
			}
			PaintOps (c, a, path + "\n", closed, false);
		} else if (n == "text") {
			const size_t end = svg.find ("</text>", i);
			std::string txt = Entities (svg.substr (i, (end == std::string::npos ? svg.size () : end) - i));
			// hiq etiketat e brendshme (tspan)
			std::string clean;
			bool in = false;
			for (char ch : txt) { if (ch == '<') in = true; else if (ch == '>') in = false; else if (!in) clean += ch; }
			i = end == std::string::npos ? svg.size () : end + 7;
			const double fs = Num (a, "font-size", 10) * c.s;
			const bool bold = Attr (a, "font-weight") == "700" || Attr (a, "font-weight") == "bold";
			double x = c.ox + Num (a, "x") * c.s;
			const std::string anchor = Attr (a, "text-anchor");
			const double w = Width (clean, bold, fs);
			if (anchor == "middle") x -= w / 2.0;
			else if (anchor == "end") x -= w;
			bool none = false;
			const unsigned col = ParseColor (Attr (a, "fill"), 0x1d2733, &none);
			c.o += TextOps (clean, bold, fs, x, c.oy - Num (a, "y") * c.s, col);
		}
	}
}

}	// namespace

std::string ToPdf (const Doc& doc, const std::string& footerLeft)
{
	const double PW = doc.landscape ? 842.0 : 595.0, PH = doc.landscape ? 595.0 : 842.0;
	const double M = 42.0, L = M, R = PW - M, Wc = R - L, top = PH - M - 10.0, bottom = M + 16.0;
	const double base = 9.2;
	std::vector<std::string> pages (1);
	double y = top;
	auto newPage = [&] () { pages.emplace_back (); y = top; };
	auto need = [&] (double h) { if (y - h < bottom && y < top - 1.0) newPage (); };
	auto para = [&] (const std::vector<Run>& runs, double size, double indent, double before, double after) {
		const std::vector<Word> words = Words (runs, size);
		const std::vector<Line> lines = Wrap (words, Wc - indent, size);
		const double lh = size * 1.32;
		y -= before;
		for (const Line& l : lines) {
			need (lh);
			y -= lh;
			pages.back () += DrawLine (l, L + indent, y + size * 0.25, size);
		}
		y -= after;
	};
	for (const Block& b : doc.blocks) {
		if (b.kind == Block::Heading) {
			const double sz = b.level == 1 ? 15.0 : (b.level == 2 ? 11.8 : 10.4);
			need (sz * 3.0);
			para (b.runs, sz, 0.0, b.level == 1 ? 6.0 : 9.0, 3.0);
			if (b.level == 2) pages.back () += Rgb (0x135027, "RG") + "0.6 w " + Fx (L) + " " + Fx (y + 1.0) + " m " + Fx (R) + " " + Fx (y + 1.0) + " l S\n";
			y -= 3.0;
		} else if (b.kind == Block::Para) {
			para (b.runs, b.note ? base * 0.9 : base, 0.0, 1.5, 4.0);
		} else if (b.kind == Block::List) {
			int n = 0;
			for (const auto& it : b.items) {
				++n;
				std::vector<Run> runs;
				Run mark;
				mark.text = b.ordered ? std::to_string (n) + ". " : "\xE2\x80\xA2 ";
				runs.push_back (mark);
				runs.insert (runs.end (), it.begin (), it.end ());
				para (runs, base, 10.0, 0.5, 1.0);
			}
			y -= 3.0;
		} else if (b.kind == Block::Svg) {
			const size_t e = b.svg.find ('>');
			const Tag t = ParseTag (b.svg.substr (1, e - 1));
			const double sw = Num (t.attr, "width", 600), sh = Num (t.attr, "height", 300);
			double s = std::min (Wc / sw, 0.85);
			if (sh * s > top - bottom) s = (top - bottom) / sh;
			need (sh * s + 6.0);
			SvgCtx c { L, y - 3.0, s, std::string () };
			Svg (c, b.svg);
			pages.back () += "q\n" + c.o + "Q\n";
			y -= sh * s + 8.0;
		} else if (b.kind == Block::Table) {
			size_t ncol = 0;
			for (const auto& r : b.rows) { size_t k = 0; for (const Cell& c : r) k += static_cast<size_t> (c.colspan); ncol = std::max (ncol, k); }
			if (ncol == 0) continue;
			const double pad = 3.0, fs = ncol > 7 ? base * 0.86 : base * 0.95;
			std::vector<double> nat (ncol, 0.0), mn (ncol, 18.0);
			for (const auto& r : b.rows) {
				size_t col = 0;
				for (const Cell& c : r) {
					if (c.colspan == 1 && col < ncol) {
						const std::vector<Word> ws = Words (c.runs, fs);
						double total = 0.0, longest = 0.0;
						for (const Word& w : ws) { total += w.w + 2.6; longest = std::max (longest, w.w); }
						nat[col] = std::max (nat[col], std::min (total, Wc * 0.6) + 2 * pad);
						mn[col] = std::max (mn[col], std::min (longest, Wc * 0.35) + 2 * pad);
					}
					col += static_cast<size_t> (c.colspan);
				}
			}
			double sn = 0.0, sm = 0.0;
			for (size_t k = 0; k < ncol; ++k) { nat[k] = std::max (nat[k], mn[k]); sn += nat[k]; sm += mn[k]; }
			std::vector<double> wd (ncol);
			if (sn <= Wc) for (size_t k = 0; k < ncol; ++k) wd[k] = nat[k] * Wc / sn;
			else if (sm <= Wc) for (size_t k = 0; k < ncol; ++k) wd[k] = mn[k] + (Wc - sm) * (nat[k] - mn[k]) / std::max (1e-6, sn - sm);
			else for (size_t k = 0; k < ncol; ++k) wd[k] = mn[k] * Wc / sm;
			size_t headRows = 0;
			for (const auto& r : b.rows) { bool all = !r.empty (); for (const Cell& c : r) all = all && c.header; if (all) ++headRows; else break; }
			struct RowLayout { double h = 0.0; std::vector<std::vector<Word>> cw; std::vector<std::vector<Line>> cl; std::vector<double> cwid; };
			auto layoutRow = [&] (const std::vector<Cell>& r, RowLayout& out) {
				out = RowLayout ();
				size_t col = 0;
				out.cw.reserve (r.size ());
				for (const Cell& c : r) {
					double w = 0.0;
					for (int k = 0; k < c.colspan && col + static_cast<size_t> (k) < ncol; ++k) w += wd[col + static_cast<size_t> (k)];
					col += static_cast<size_t> (c.colspan);
					out.cwid.push_back (w);
					out.cw.push_back (Words (c.runs, fs));
				}
				for (size_t k = 0; k < r.size (); ++k) {
					out.cl.push_back (Wrap (out.cw[k], out.cwid[k] - 2 * pad, fs));
					out.h = std::max (out.h, out.cl.back ().size () * fs * 1.25 + 2 * pad);
				}
			};
			auto paint = [&] (const std::vector<Cell>& r, double h, const std::vector<std::vector<Line>>& cl, const std::vector<double>& cwid) {
				double x = L;
				std::string& pg = pages.back ();
				for (size_t k = 0; k < r.size (); ++k) {
					const Cell& c = r[k];
					if (c.bg != 0xFFFFFF) pg += Rgb (c.bg, "rg") + Fx (x) + " " + Fx (y - h) + " " + Fx (cwid[k]) + " " + Fx (h) + " re f\n";
					pg += Rgb (0xc3cbd3, "RG") + "0.4 w " + Fx (x) + " " + Fx (y - h) + " " + Fx (cwid[k]) + " " + Fx (h) + " re S\n";
					double ty = y - pad;
					for (const Line& l : cl[k]) {
						ty -= fs * 1.25;
						double tx = x + pad;
						if (c.number) tx = x + cwid[k] - pad - l.w;
						else if (c.center) tx = x + (cwid[k] - l.w) / 2.0;
						pg += DrawLine (l, tx, ty + fs * 0.3, fs);
					}
					x += cwid[k];
				}
			};
			y -= 2.0;
			for (size_t ri = 0; ri < b.rows.size (); ++ri) {
				RowLayout m;
				layoutRow (b.rows[ri], m);
				if (y - m.h < bottom) {
					newPage ();
					for (size_t hr = 0; hr < headRows && ri >= headRows; ++hr) { RowLayout mh; layoutRow (b.rows[hr], mh); paint (b.rows[hr], mh.h, mh.cl, mh.cwid); y -= mh.h; }
				}
				paint (b.rows[ri], m.h, m.cl, m.cwid);
				y -= m.h;
			}
			y -= 7.0;
		}
	}
	// koka dhe fundi i faqes
	const int total = static_cast<int> (pages.size ());
	for (int p = 0; p < total; ++p) {
		std::string& pg = pages[static_cast<size_t> (p)];
		pg += Rgb (0xc3cbd3, "RG") + "0.4 w " + Fx (L) + " " + Fx (M) + " m " + Fx (R) + " " + Fx (M) + " l S\n";
		pg += TextOps (footerLeft + (doc.title.empty () ? std::string () : " \xC2\xB7 " + doc.title), false, 7.5, L, M - 10.0, 0x5c6b79);
		const std::string pn = "Faqja " + std::to_string (p + 1) + " / " + std::to_string (total);
		pg += TextOps (pn, false, 7.5, R - Width (pn, false, 7.5), M - 10.0, 0x5c6b79);
	}
	// objektet
	std::string out = "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n";
	std::vector<size_t> off;
	auto obj = [&] (const std::string& body) { off.push_back (out.size ()); out += std::to_string (off.size ()) + " 0 obj\n" + body + "\nendobj\n"; };
	obj ("<< /Type /Catalog /Pages 2 0 R >>");
	std::string kids;
	for (int p = 0; p < total; ++p) kids += std::to_string (6 + 2 * p) + " 0 R ";
	obj ("<< /Type /Pages /Kids [" + kids + "] /Count " + std::to_string (total) + " >>");
	obj ("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>");
	obj ("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold /Encoding /WinAnsiEncoding >>");
	obj ("<< /Type /Font /Subtype /Type1 /BaseFont /Symbol >>");
	for (int p = 0; p < total; ++p) {
		obj ("<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " + Fx (PW) + " " + Fx (PH) + "] /Resources << /Font << /F1 3 0 R /F2 4 0 R /F3 5 0 R >> >> /Contents " + std::to_string (7 + 2 * p) + " 0 R >>");
		const std::string& c = pages[static_cast<size_t> (p)];
		obj ("<< /Length " + std::to_string (c.size ()) + " >>\nstream\n" + c + "\nendstream");
	}
	const size_t xref = out.size ();
	out += "xref\n0 " + std::to_string (off.size () + 1) + "\n0000000000 65535 f \n";
	for (size_t o : off) { char b[24]; std::snprintf (b, sizeof (b), "%010zu 00000 n \n", o); out += b; }
	out += "trailer\n<< /Size " + std::to_string (off.size () + 1) + " /Root 1 0 R >>\nstartxref\n" + std::to_string (xref) + "\n%%EOF\n";
	return out;
}

// ============================================================================= DOCX
namespace {

std::string X (const std::string& s)
{
	std::string o;
	for (char c : s) {
		if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;";
		else if (static_cast<unsigned char> (c) < 0x20 && c != '\t') continue;
		else o += c;
	}
	return o;
}

std::string Hex (unsigned c) { char b[8]; std::snprintf (b, sizeof (b), "%06X", c & 0xFFFFFF); return b; }

std::string Runs (const std::vector<Run>& runs, int halfPts)
{
	std::string o;
	for (const Run& r : runs) {
		if (r.lineBreak) { o += "<w:r><w:br/></w:r>"; continue; }
		if (r.text.empty ()) continue;
		o += "<w:r><w:rPr>";
		if (r.bold) o += "<w:b/>";
		if (r.color != 0x1d2733) o += "<w:color w:val=\"" + Hex (r.color) + "\"/>";
		o += "<w:sz w:val=\"" + std::to_string (r.small ? halfPts - 2 : halfPts) + "\"/>";
		if (r.sub) o += "<w:vertAlign w:val=\"subscript\"/>";
		if (r.sup) o += "<w:vertAlign w:val=\"superscript\"/>";
		o += "</w:rPr><w:t xml:space=\"preserve\">" + X (r.text) + "</w:t></w:r>";
	}
	return o;
}

}	// namespace

std::string ToDocx (const Doc& doc)
{
	std::string body;
	for (const Block& b : doc.blocks) {
		if (b.kind == Block::Heading) {
			const int sz = b.level == 1 ? 32 : (b.level == 2 ? 24 : 21);
			std::vector<Run> r = b.runs;
			for (Run& x : r) x.bold = true;
			body += "<w:p><w:pPr><w:pStyle w:val=\"Heading" + std::to_string (b.level) + "\"/><w:spacing w:before=\"240\" w:after=\"80\"/></w:pPr>" + Runs (r, sz) + "</w:p>";
		} else if (b.kind == Block::Para) {
			body += "<w:p><w:pPr><w:spacing w:after=\"80\"/></w:pPr>" + Runs (b.runs, b.note ? 17 : 19) + "</w:p>";
		} else if (b.kind == Block::List) {
			int n = 0;
			for (const auto& it : b.items) {
				++n;
				std::vector<Run> r;
				Run m;
				m.text = b.ordered ? std::to_string (n) + ". " : "\xE2\x80\xA2 ";
				r.push_back (m);
				r.insert (r.end (), it.begin (), it.end ());
				body += "<w:p><w:pPr><w:ind w:left=\"360\" w:hanging=\"240\"/><w:spacing w:after=\"40\"/></w:pPr>" + Runs (r, 19) + "</w:p>";
			}
		} else if (b.kind == Block::Svg) {
			Run r;
			r.text = "[Figur\xC3\xAB: shihni versionin PDF ose HTML t\xC3\xAB dokumentit]";
			r.small = true;
			r.color = 0x5c6b79;
			body += "<w:p>" + Runs ({ r }, 18) + "</w:p>";
		} else if (b.kind == Block::Table) {
			size_t ncol = 0;
			for (const auto& r : b.rows) { size_t k = 0; for (const Cell& c : r) k += static_cast<size_t> (c.colspan); ncol = std::max (ncol, k); }
			body += "<w:tbl><w:tblPr><w:tblW w:w=\"5000\" w:type=\"pct\"/><w:tblBorders>";
			for (const char* s : { "top", "left", "bottom", "right", "insideH", "insideV" }) body += std::string ("<w:") + s + " w:val=\"single\" w:sz=\"4\" w:color=\"C3CBD3\"/>";
			body += "</w:tblBorders><w:tblCellMar><w:left w:w=\"60\" w:type=\"dxa\"/><w:right w:w=\"60\" w:type=\"dxa\"/></w:tblCellMar></w:tblPr><w:tblGrid>";
			for (size_t k = 0; k < ncol; ++k) body += "<w:gridCol/>";
			body += "</w:tblGrid>";
			for (const auto& r : b.rows) {
				bool head = !r.empty ();
				for (const Cell& c : r) head = head && c.header;
				body += head ? "<w:tr><w:trPr><w:tblHeader/></w:trPr>" : "<w:tr>";
				for (const Cell& c : r) {
					body += "<w:tc><w:tcPr>";
					if (c.colspan > 1) body += "<w:gridSpan w:val=\"" + std::to_string (c.colspan) + "\"/>";
					if (c.bg != 0xFFFFFF) body += "<w:shd w:val=\"clear\" w:color=\"auto\" w:fill=\"" + Hex (c.bg) + "\"/>";
					body += "</w:tcPr><w:p><w:pPr><w:spacing w:after=\"0\"/>" + std::string (c.number ? "<w:jc w:val=\"right\"/>" : (c.center ? "<w:jc w:val=\"center\"/>" : "")) + "</w:pPr>" + Runs (c.runs, ncol > 7 ? 16 : 18) + "</w:p></w:tc>";
				}
				body += "</w:tr>";
			}
			body += "</w:tbl><w:p/>";
		}
	}
	const std::string sect = doc.landscape ? "<w:sectPr><w:pgSz w:w=\"16838\" w:h=\"11906\" w:orient=\"landscape\"/><w:pgMar w:top=\"850\" w:right=\"850\" w:bottom=\"850\" w:left=\"850\" w:header=\"400\" w:footer=\"400\" w:gutter=\"0\"/></w:sectPr>"
										   : "<w:sectPr><w:pgSz w:w=\"11906\" w:h=\"16838\"/><w:pgMar w:top=\"1000\" w:right=\"900\" w:bottom=\"1000\" w:left=\"1100\" w:header=\"500\" w:footer=\"500\" w:gutter=\"0\"/></w:sectPr>";
	const std::string document = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>" + body + sect + "</w:body></w:document>";
	const std::string styles = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><w:styles xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">"
		"<w:docDefaults><w:rPrDefault><w:rPr><w:rFonts w:ascii=\"Calibri\" w:hAnsi=\"Calibri\" w:cs=\"Calibri\"/><w:sz w:val=\"19\"/><w:color w:val=\"1D2733\"/><w:lang w:val=\"sq-AL\"/></w:rPr></w:rPrDefault>"
		"<w:pPrDefault><w:pPr><w:spacing w:after=\"80\" w:line=\"264\" w:lineRule=\"auto\"/></w:pPr></w:pPrDefault></w:docDefaults>"
		"<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\"><w:name w:val=\"Normal\"/></w:style>"
		"<w:style w:type=\"paragraph\" w:styleId=\"Heading1\"><w:name w:val=\"heading 1\"/><w:basedOn w:val=\"Normal\"/><w:pPr><w:outlineLvl w:val=\"0\"/></w:pPr><w:rPr><w:color w:val=\"002142\"/></w:rPr></w:style>"
		"<w:style w:type=\"paragraph\" w:styleId=\"Heading2\"><w:name w:val=\"heading 2\"/><w:basedOn w:val=\"Normal\"/><w:pPr><w:outlineLvl w:val=\"1\"/></w:pPr><w:rPr><w:color w:val=\"135027\"/></w:rPr></w:style>"
		"<w:style w:type=\"paragraph\" w:styleId=\"Heading3\"><w:name w:val=\"heading 3\"/><w:basedOn w:val=\"Normal\"/><w:pPr><w:outlineLvl w:val=\"2\"/></w:pPr><w:rPr><w:color w:val=\"135027\"/></w:rPr></w:style></w:styles>";
	const std::string types = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
		"<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/><Default Extension=\"xml\" ContentType=\"application/xml\"/>"
		"<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/>"
		"<Override PartName=\"/word/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml\"/>"
		"<Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/></Types>";
	const std::string rels = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
		"<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/>"
		"<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" Target=\"docProps/core.xml\"/></Relationships>";
	const std::string docRels = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
		"<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/></Relationships>";
	const std::string core = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><cp:coreProperties xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" xmlns:dc=\"http://purl.org/dc/elements/1.1/\">"
		"<dc:title>" + X (doc.title) + "</dc:title><dc:creator>ARBS Studio</dc:creator></cp:coreProperties>";
	return Xlsx::ZipStore ({ { "[Content_Types].xml", types }, { "_rels/.rels", rels }, { "word/document.xml", document }, { "word/_rels/document.xml.rels", docRels }, { "word/styles.xml", styles }, { "docProps/core.xml", core } });
}

}	// namespace Export
}	// namespace ARBS
