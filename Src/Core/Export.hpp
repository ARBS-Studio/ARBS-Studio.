// =============================================================================
// ARBS Studio - Core : Export.hpp
// Eksporti i dokumenteve te ARBS (HTML i gjeneruar nga Reports) ne PDF dhe DOCX te verteta (15.3, 15.4),
// pa programe te jashtme. Mbeshtetet nenbashkesia e HTML qe perdorin raportet: h1-h3, p, br, b/strong,
// span (note, ok, ko, warn), sub/sup, table/tr/th/td (colspan), ul/ol/li, div dhe SVG (rect, line,
// polyline, polygon, circle, path M/L/H/V/Z, text). PDF: Helvetica + Symbol (shkronjat greke, <= >=).
// =============================================================================
#pragma once

#include <string>
#include <vector>

namespace ARBS {
namespace Export {

struct Run {
	std::string text;			// UTF-8
	bool bold = false, small = false, sub = false, sup = false, lineBreak = false;
	unsigned color = 0x1d2733;
};

struct Cell {
	std::vector<Run> runs;
	bool header = false, number = false, center = false;
	int colspan = 1;
	unsigned bg = 0xFFFFFF;
};

struct Block {
	enum Kind { Heading, Para, Table, List, Svg } kind = Para;
	int level = 0;					// Heading: 1-3
	bool note = false, ordered = false, sumRow = false;
	std::vector<Run> runs;
	std::vector<std::vector<Cell>> rows;
	std::vector<std::vector<Run>> items;
	std::string svg;
};

struct Doc {
	std::string title;
	bool landscape = false;
	std::vector<Block> blocks;
};

Doc Parse (const std::string& html);
std::string ToPdf (const Doc& doc, const std::string& footerLeft = "ARBS Studio");
std::string ToDocx (const Doc& doc);

inline std::string HtmlToPdf (const std::string& html) { return ToPdf (Parse (html)); }
inline std::string HtmlToDocx (const std::string& html) { return ToDocx (Parse (html)); }

}	// namespace Export
}	// namespace ARBS
