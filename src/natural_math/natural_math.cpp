/********************************************
 * Copyright (c) 2026 Shun/修海 (@shun4midx) *
 * Project: Shun4miTeX                      *
 * File Type: C++ file                      *
 * File: natural_math.cpp                   *
 ****************************************** */

#include "natural_math.h"
#include <stdexcept>
#include <sstream>
#include <iomanip>

// ======== FUNCTIONS ======== //
namespace Shun4miTeX::Natural {

// Special symbols but normal text

std::string escapeLaTeXTextChar(char c) {
    switch (c) {
        case '#': return "\\#";
        case '$': return "\\$";
        case '%': return "\\%";
        case '&': return "\\&";
        case '_': return "\\_";
        case '{': return "\\{";
        case '}': return "\\}";
        case '~': return "\\textasciitilde{}";
        case '^': return "\\textasciicircum{}";
        case '\\': return "\\textbackslash{}";
        case '<': return "\\textless{}";
        case '>': return "\\textgreater{}";
        default: return std::string(1, c);
    }
}

std::string trimLeadingNewlines(const std::string& s) {
    std::size_t i = 0;

    while (i < s.size() && (s[i] == '\n' || s[i] == '\r')) {
        ++i;
    }

    return s.substr(i);
}

std::string escapeLaTeXText(const std::string& s) {
    std::string input = s;
    std::string out;

    for (std::size_t i = 0; i < input.size();) {
        if (input[i] == '\n') {
            std::size_t j = i;

            while (j < input.size() && input[j] == '\n') {
                ++j;
            }

            std::size_t newline_count = j - i;

            // Keep the first newline literal
            out += "\\newline\n";

            // Convert every newline into a forced line break
            for (std::size_t k = 1; k < newline_count - 1; ++k) {
                out += "\\newline";
            }

            if (newline_count > 1) {
                out += "\n\n";
            }

            i = j;
            continue;
        }

        out += escapeLaTeXTextChar(input[i]);
        ++i;
    }

    return out;
}

std::size_t countLeadingNewlines(const std::string& s) {
    std::size_t i = 0;
    std::size_t count = 0;

    while (i < s.size()) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') {
            i += 2;
            ++count;
        } else if (s[i] == '\n' || s[i] == '\r') {
            ++i;
            ++count;
        } else {
            break;
        }
    }

    return count;
}

std::size_t countTrailingNewlines(const std::string& s) {
    std::size_t i = s.size();
    std::size_t count = 0;

    while (i > 0) {
        if (i >= 2 && s[i - 2] == '\r' && s[i - 1] == '\n') {
            i -= 2;
            ++count;
        } else if (s[i - 1] == '\n' || s[i - 1] == '\r') {
            --i;
            ++count;
        } else {
            break;
        }
    }

    return count;
}

std::string stripLeadingNewlines(const std::string& s) {
    std::size_t i = 0;

    while (i < s.size()) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') {
            i += 2;
        } else if (s[i] == '\n' || s[i] == '\r') {
            ++i;
        } else {
            break;
        }
    }

    return s.substr(i);
}

std::string stripTrailingNewlines(const std::string& s) {
    std::size_t i = s.size();

    while (i > 0) {
        if (i >= 2 && s[i - 2] == '\r' && s[i - 1] == '\n') {
            i -= 2;
        } else if (s[i - 1] == '\n' || s[i - 1] == '\r') {
            --i;
        } else {
            break;
        }
    }

    return s.substr(0, i);
}

std::string displayBoundarySpacing(std::size_t newline_count, bool after_display = false) {
    if (newline_count <= 1) {
        return "";
    }

    newline_count -= after_display;

    double em = 0.5 * static_cast<double>(newline_count);

    std::ostringstream oss;
    oss << "\n\\shunvspace{" << std::fixed << std::setprecision(2) << em << "em}\n";

    if (after_display) {
        oss << "\\noindent{}";
    }

    return oss.str();
}

bool startsWithAt(const std::string& s, std::size_t pos, const std::string& token);
std::size_t utf8CharLen(unsigned char c);
std::vector<NaturalChunk> spliceNaturalText(const std::string& full_natural_text);
std::size_t findMatchingBrace(const std::string& s, std::size_t open_pos);
std::string fuseTeXBody(const std::string& body);

std::string convertSpecialFunctions(const std::string& input);
std::string trim(const std::string& s);
std::size_t findMatchingParen(const std::string& s, std::size_t open_pos);
std::string naturalMathFragmentToLaTeX(const std::string& input);
std::string listToLaTeX(const std::string& kind, const std::string& body);
std::string naturalDisplaySegmentToLaTeX(const std::string& input);
std::string naturalSegmentToLaTeX(const std::string& natural_segment);

// Main function
std::string naturalToLaTeX(const std::string& full_natural_text) {
    std::string natural_text = trimLeadingNewlines(full_natural_text);

    std::vector<NaturalChunk> spliced_chunks = spliceNaturalText(natural_text);

    for (std::size_t idx = 0; idx < spliced_chunks.size(); ++idx) {
        auto& chunk = spliced_chunks[idx];

        if (chunk.kind == NaturalChunkKind::Text) {
            bool after_display = idx > 0 && spliced_chunks[idx - 1].kind == NaturalChunkKind::DisplayMath;
            bool before_display = idx + 1 < spliced_chunks.size() && spliced_chunks[idx + 1].kind == NaturalChunkKind::DisplayMath;

            std::string text = chunk.text;
            std::string prefix;
            std::string suffix;

            if (after_display) {
                std::size_t n = countLeadingNewlines(text);
                prefix = displayBoundarySpacing(n, true);
                text = stripLeadingNewlines(text);
            }

            if (before_display) {
                std::size_t n = countTrailingNewlines(text);
                suffix = displayBoundarySpacing(n, false);
                text = stripTrailingNewlines(text);
            }

            chunk.text = prefix + escapeLaTeXText(text) + suffix;
        } else if (chunk.kind == NaturalChunkKind::TeX) {
            chunk.text = fuseTeXBody(chunk.text);
        } else if (chunk.kind == NaturalChunkKind::RawTeX) {
            // Leave completely untouched.
        } else if (chunk.kind == NaturalChunkKind::DisplayMath) {
            chunk.text = naturalDisplaySegmentToLaTeX(chunk.text);
        } else {
            chunk.text = naturalSegmentToLaTeX(chunk.text);
        }
    }

    return fuseSplicedText(spliced_chunks);
}

// Parse and stitch sections
std::vector<NaturalChunk> spliceNaturalText(const std::string& full_natural_text) {
    std::vector<NaturalChunk> chunks;

    std::size_t i = 0;
    std::size_t text_start = 0;

    auto pushText = [&](std::size_t end) {
        if (end > text_start) {
            chunks.push_back({full_natural_text.substr(text_start, end - text_start), NaturalChunkKind::Text});
        }
    };

    while (i < full_natural_text.size()) {
        // Detect tex/rawtex/raw BEFORE @@ math delimiters, otherwise @@ inside tex{...} splits the TeX block apart.
        if (startsWithAt(full_natural_text, i, "rawtex{") ||
        startsWithAt(full_natural_text, i, "raw{") ||
        startsWithAt(full_natural_text, i, "tex{")) {

        bool is_raw = false;
        std::size_t name_len = 0;

        if (startsWithAt(full_natural_text, i, "rawtex{")) {
            is_raw = true;
            name_len = std::string("rawtex").size();
        } else if (startsWithAt(full_natural_text, i, "raw{")) {
            is_raw = true;
            name_len = std::string("raw").size();
        } else {
            is_raw = false;
            name_len = std::string("tex").size();
        }

        std::size_t open_pos = i + name_len;
        std::size_t close_pos = findMatchingBrace(full_natural_text, open_pos);

        if (close_pos != std::string::npos) {
            pushText(i);

            chunks.push_back({
                full_natural_text.substr(open_pos + 1, close_pos - open_pos - 1),
                is_raw ? NaturalChunkKind::RawTeX : NaturalChunkKind::TeX
            });

            i = close_pos + 1;
            text_start = i;
            continue;
        }

        // If unmatched, fall through and treat as normal text.
    }

        std::string delimiter;
        NaturalChunkKind math_kind;

        if (full_natural_text.compare(i, 3, "@@@") == 0) {
            delimiter = "@@@";
            math_kind = NaturalChunkKind::DisplayMath;
        } else if (full_natural_text.compare(i, 2, "@@") == 0) {
            delimiter = "@@";
            math_kind = NaturalChunkKind::InlineMath;
        } else {
            ++i;
            continue;
        }

        pushText(i);

        std::size_t math_start = i + delimiter.size();
        std::size_t math_end = full_natural_text.find(delimiter, math_start);

        // Unmatched delimiter: treat the rest as normal text.
        if (math_end == std::string::npos) {
            chunks.push_back({full_natural_text.substr(i), NaturalChunkKind::Text});
            return chunks;
        }

        chunks.push_back({full_natural_text.substr(math_start, math_end - math_start), math_kind});

        i = math_end + delimiter.size();
        text_start = i;
    }

    if (text_start < full_natural_text.size()) {
        chunks.push_back({full_natural_text.substr(text_start), NaturalChunkKind::Text});
    }

    return chunks;
}

std::string fuseSplicedText(const std::vector<NaturalChunk>& spliced_text) {
    std::string result;

    for (const auto& chunk : spliced_text) {
        if (chunk.kind == NaturalChunkKind::Text) {
            result += chunk.text;
        } else if (chunk.kind == NaturalChunkKind::InlineMath) {
            result += ("$" + chunk.text + "$");
        } else if (chunk.kind == NaturalChunkKind::DisplayMath) {
            if (chunk.text.find("\\begin{itemize}") != std::string::npos || chunk.text.find("\\begin{enumerate}") != std::string::npos) {
                result += chunk.text;
            } else {
                result += "\\[" + chunk.text + "\\]";
            }
        } else if (chunk.kind == NaturalChunkKind::TeX || chunk.kind == NaturalChunkKind::RawTeX) {
            result += chunk.text;
        } else if (chunk.kind == NaturalChunkKind::DisplayMath) {
            result += chunk.text;
        }
    }

    return result;
}

bool isDisplayListBlock(const std::string& s) {
    return s.find("\\begin{itemize}") != std::string::npos || s.find("\\begin{enumerate}") != std::string::npos;
}

std::string fuseTeXBody(const std::string& body) {
    std::vector<NaturalChunk> chunks = spliceNaturalText(body);
    std::string out;

    for (const auto& chunk : chunks) {
        if (chunk.kind == NaturalChunkKind::Text) {
            // Inside tex{...}, normal text is raw TeX.
            out += chunk.text;
        } else if (chunk.kind == NaturalChunkKind::InlineMath) {
            out += "$" + naturalSegmentToLaTeX(chunk.text) + "$";
        } else if (chunk.kind == NaturalChunkKind::DisplayMath) {
            std::string parsed = naturalSegmentToLaTeX(chunk.text);

            if (isDisplayListBlock(parsed)) {
                out += parsed;
            } else {
                out += "\\[" + parsed + "\\]";
            }
        } else if (chunk.kind == NaturalChunkKind::TeX) {
            out += fuseTeXBody(chunk.text);
        } else if (chunk.kind == NaturalChunkKind::RawTeX) {
            out += chunk.text;
        }
    }

    return out;
}

std::string joinVector(const std::vector<std::string>& str_vec, const std::string& sep) {
    std::string result;

    for (std::size_t i = 0; i < str_vec.size(); ++i) {
        if (i > 0) {
            result += sep;
        }
        result += str_vec[i];
    }

    return result;
}

// Helpful functions for conversion
bool startsWithAt(const std::string& s, std::size_t pos,const std::string& token) {
    return (pos + token.size() <= s.size()) && (s.compare(pos, token.size(), token) == 0);
}

std::size_t utf8CharLen(unsigned char c) {
    if ((c & 0b10000000) == 0) return 1;
    if ((c & 0b11100000) == 0b11000000) return 2;
    if ((c & 0b11110000) == 0b11100000) return 3;
    if ((c & 0b11111000) == 0b11110000) return 4;
    return 1;
}

std::string replaceAllFromMap(const std::string& input, const std::unordered_map<std::string, std::string>& replacements) {
    std::string result = input;

    for (const auto& [from, to] : replacements) {
        std::size_t pos = 0;

        while ((pos = result.find(from, pos)) != std::string::npos) {
            result.replace(pos, from.size(), to);
            pos += to.size();
        }
    }

    return result;
}

std::string matchTokenAt(const std::string& s, std::size_t pos, const std::unordered_map<std::string, std::string>& mp) {
    for (const auto& [key, value] : mp) {
        if (startsWithAt(s, pos, key)) {
            return key;
        }
    }

    return "";
}

std::string convertSuperSubDigits(const std::string& input) {
    std::string out;

    for (std::size_t i = 0; i < input.size();) {
        std::string key = matchTokenAt(input, i, SUPERSCRIPTS);

        if (!key.empty()) {
            std::string digits;

            while (!key.empty()) {
                digits += SUPERSCRIPTS.at(key);
                i += key.size();
                key = matchTokenAt(input, i, SUPERSCRIPTS);
            }

            out += "^{" + digits + "}";
            continue;
        }

        key = matchTokenAt(input, i, SUBSCRIPTS);

        if (!key.empty()) {
            std::string digits;

            while (!key.empty()) {
                digits += SUBSCRIPTS.at(key);
                i += key.size();
                key = matchTokenAt(input, i, SUBSCRIPTS);
            }

            out += "_{" + digits + "}";
            continue;
        }

        std::size_t len = utf8CharLen(static_cast<unsigned char>(input[i]));
        out.append(input, i, len);
        i += len;
    }

    return out;
}

bool isWordChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c));
}

bool hasWordBoundary(const std::string& s, std::size_t pos, std::size_t len) {
    // Do not replace inside already-created LaTeX commands e.g. \pi
    if (pos > 0 && s[pos - 1] == '\\') {
        return false;
    }

    bool left_ok = (pos == 0) || !isWordChar(s[pos - 1]);
    bool right_ok = (pos + len >= s.size()) || !isWordChar(s[pos + len]);
    return left_ok && right_ok;
}


std::string replaceWholeWordFromMap(const std::string& input, const std::unordered_map<std::string, std::string>& replacements) {
    std::string result = input;

    for (const auto& [from, to] : replacements) {
        std::size_t pos = 0;

        while ((pos = result.find(from, pos)) != std::string::npos) {
            if (!hasWordBoundary(result, pos, from.size())) {
                pos += from.size();
                continue;
            }

            result.replace(pos, from.size(), to);
            pos += to.size();
        }
    }

    return result;
}

// Convert dedicated segments
std::size_t findMatchingParen(const std::string& s, std::size_t open_pos) {
    if (open_pos >= s.size() || s[open_pos] != '(') {
        return std::string::npos;
    }

    int depth = 0;

    for (std::size_t i = open_pos; i < s.size(); ++i) {
        if (s[i] == '(') {
            ++depth;
        } else if (s[i] == ')') {
            --depth;
            if (depth == 0) {
                return i;
            }
        }
    }

    return std::string::npos;
}

std::size_t findMatchingBrace(const std::string& s, std::size_t open_pos) {
    if (open_pos >= s.size() || s[open_pos] != '{') {
        return std::string::npos;
    }

    int depth = 0;

    for (std::size_t i = open_pos; i < s.size(); ++i) {
        // Skip escaped chars like \{, \}, \%
        if (s[i] == '\\' && i + 1 < s.size()) {
            ++i;
            continue;
        }

        if (s[i] == '{') {
            ++depth;
        } else if (s[i] == '}') {
            --depth;

            if (depth == 0) {
                return i;
            }
        }
    }

    return std::string::npos;
}

std::string convertScripts(const std::string& input) {
    std::string out;

    for (std::size_t i = 0; i < input.size();) {
        if ((input[i] == '^' || input[i] == '_') && i + 1 < input.size()) {
            char op = input[i];

            // Recursive grouped script:
            // x_(n + 1), x^(alpha + beta), mu_(text(test))
            if (input[i + 1] == '(') {
                std::size_t open_pos = i + 1;
                std::size_t close_pos = findMatchingParen(input, open_pos);

                if (close_pos != std::string::npos) {
                    std::string inside = input.substr(open_pos + 1, close_pos - open_pos - 1);

                    out += op;
                    out += "{";
                    out += naturalSegmentToLaTeX(inside);
                    out += "}";

                    i = close_pos + 1;
                    continue;
                }
            }

            // Simple one-token script:
            // x_i, x^2, mu_s
            if (std::isalnum(static_cast<unsigned char>(input[i + 1]))) {
                std::size_t start = i + 1;
                std::size_t j = start;

                while (j < input.size() && std::isalnum(static_cast<unsigned char>(input[j]))) {
                    ++j;
                }

                std::string inside = input.substr(start, j - start);

                out += op;
                out += "{";
                out += naturalSegmentToLaTeX(inside);
                out += "}";

                i = j;
                continue;
            }
        }

        std::size_t len = utf8CharLen(static_cast<unsigned char>(input[i]));
        out.append(input, i, len);
        i += len;
    }

    return out;
}

std::string matchOperatorAt(const std::string& s, std::size_t pos) {
    // Longest first because <= / < etc-style overlaps can get cursed later
    static const std::vector<std::string> operator_keys = { "<=>", "<->", "=>", "->", "<-", "<=", ">=", "!=" };

    for (const std::string& key : operator_keys) {
        if (startsWithAt(s, pos, key)) {
            auto it = OPERATORS.find(key);
            if (it != OPERATORS.end()) {
                return key;
            }
        }
    }

    return "";
}

std::string naturalMathFragmentToLaTeX(const std::string& input) {
    std::string result = input;

    result = replaceAllFromMap(result, UNICODE_SYMBOLS);
    result = convertSuperSubDigits(result);
    result = convertScripts(result);
    result = convertSpecialFunctions(result);

    return result;
}

std::string naturalDisplaySegmentToLaTeX(const std::string& input) {
    std::string out;
    std::size_t fragment_start = 0;
    std::size_t i = 0;

    auto appendMathFragment = [&](const std::string& fragment) {
        std::string trimmed = trim(fragment);

        if (!trimmed.empty()) {
            out += "\\[\n";
            out += naturalMathFragmentToLaTeX(trimmed);
            out += "\n\\]\n";
        }
    };

    while (i < input.size()) {
        if (!std::isalpha(static_cast<unsigned char>(input[i]))) {
            ++i;
            continue;
        }

        std::size_t name_start = i;

        while (i < input.size() && isWordChar(input[i])) {
            ++i;
        }

        std::string name = input.substr(name_start, i - name_start);
        auto it = SPECIAL_FUNCTIONS.find(name);
        if (it == SPECIAL_FUNCTIONS.end() || i >= input.size() || input[i] != '(') {
            continue;
        }

        const std::string& kind = it->second;
        if (!(kind == "BULLETS" || kind == "NUMLIST" || kind == "PARTS" || kind == "ROMANLIST")) {
            continue;
        }

        std::size_t close = findMatchingParen(input, i);
        if (close == std::string::npos) {
            continue;
        }

        appendMathFragment(input.substr(fragment_start, name_start - fragment_start));

        std::string body = input.substr(i + 1, close - i - 1);

        out += listToLaTeX(kind, body);
        out += "\n";

        i = close + 1;
        fragment_start = i;
    }

    appendMathFragment(input.substr(fragment_start));

    return out;
}

std::string naturalSegmentToLaTeX(const std::string& natural_segment) {
    std::string out;
    std::size_t fragment_start = 0;
    std::size_t i = 0;

    while (i < natural_segment.size()) {
        if (!std::isalpha(static_cast<unsigned char>(natural_segment[i]))) {
            ++i;
            continue;
        }

        std::size_t name_start = i;
        while (i < natural_segment.size() && isWordChar(natural_segment[i])) {
            ++i;
        }

        std::string name = natural_segment.substr(name_start, i - name_start);

        auto it = SPECIAL_FUNCTIONS.find(name);
        if (it == SPECIAL_FUNCTIONS.end() || i >= natural_segment.size() || natural_segment[i] != '(') {
            continue;
        }

        const std::string& kind = it->second;
        if (!(kind == "BULLETS" || kind == "NUMLIST" || kind == "PARTS" || kind == "ROMANLIST")) {
            continue;
        }

        std::size_t close = findMatchingParen(natural_segment, i);
        if (close == std::string::npos) {
            continue;
        }

        // Convert everything before the list as ordinary math
        out += naturalMathFragmentToLaTeX(natural_segment.substr(fragment_start, name_start - fragment_start));

        // Give the original, unconverted body to the list parser
        std::string body = natural_segment.substr(i + 1, close - i - 1);
        out += listToLaTeX(kind, body);

        i = close + 1;
        fragment_start = i;
    }

    // Convert whatever follows the final list.
    out += naturalMathFragmentToLaTeX(natural_segment.substr(fragment_start));

    return out;
}

// Parsing through individual special functions
std::vector<std::string> splitTopLevel(const std::string& s, char delimiter) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    int paren_depth = 0;
    int brace_depth = 0;
    int bracket_depth = 0;

    for (std::size_t i = 0; i < s.size(); ++i) {
        char c = s[i];

        if (c == '(') ++paren_depth;
        else if (c == ')') --paren_depth;
        else if (c == '{') ++brace_depth;
        else if (c == '}') --brace_depth;
        else if (c == '[') ++bracket_depth;
        else if (c == ']') --bracket_depth;
        else if (c == delimiter && paren_depth == 0 && brace_depth == 0 && bracket_depth == 0) {
            parts.push_back(s.substr(start, i - start));
            start = i + 1;
        }
    }

    parts.push_back(s.substr(start));
    return parts;
}

std::string trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }

    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }

    return s.substr(start, end - start);
}

std::string specialFunctionToLaTeX(const std::string& function_name, const std::vector<std::string>& raw_args) {
    auto it = SPECIAL_FUNCTIONS.find(function_name);
    if (it == SPECIAL_FUNCTIONS.end()) {
        throw std::runtime_error("Unknown special function: " + function_name);
    }

    std::string kind = it->second;

    auto parseArg = [](const std::string& s) {
        return naturalSegmentToLaTeX(trim(s));
    };

    if (kind == "TEXT") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\text{" + escapeLaTeXText(raw_args[0]) + "}";
    }

    else if (kind == "DISPLAY") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }
    
        return "\\[\n" + parseArg(raw_args[0]) + "\n\\]";
    }

    else if (kind == "BOXED") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\boxed{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "SQRT") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }
        return "\\sqrt{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "FRAC") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "\\frac{" + parseArg(raw_args[0]) + "}{" + parseArg(raw_args[1]) + "}";
    }

    else if (kind == "ROOT") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "\\sqrt[" + parseArg(raw_args[0]) + "]{" + parseArg(raw_args[1]) + "}";
    }

    else if (kind == "CBRT") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\sqrt[3]{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "ABS") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\left|" + parseArg(raw_args[0]) + "\\right|";
    }

    else if (kind == "NORM") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\left\\|" + parseArg(raw_args[0]) + "\\right\\|";
    }

    else if (kind == "INT") {
        if (raw_args.size() != 4) {
            throw std::runtime_error(function_name + " expects 4 arguments");
        }

        return "\\int_{" + parseArg(raw_args[0]) + "}^{" + parseArg(raw_args[1]) + "} " + parseArg(raw_args[2]) + "\\,d" + parseArg(raw_args[3]) + " ";
    }

    else if (kind == "SUM") {
        if (raw_args.size() != 3) {
            throw std::runtime_error(function_name + " expects 3 arguments");
        }

        return "\\sum_{" + parseArg(raw_args[0]) + "}^{" + parseArg(raw_args[1]) + "} " + parseArg(raw_args[2]) + " ";
    }

    else if (kind == "PROD") {
        if (raw_args.size() != 3) {
            throw std::runtime_error(function_name + " expects 3 arguments");
        }

        return "\\prod_{" + parseArg(raw_args[0]) + "}^{" + parseArg(raw_args[1]) + "} " + parseArg(raw_args[2]) + " ";
    }

    else if (kind == "LIM") {
        if (raw_args.size() != 3) {
            throw std::runtime_error(function_name + " expects 3 arguments");
        }

        return "\\lim_{" + parseArg(raw_args[0]) + "\\to " + parseArg(raw_args[1]) + "} " + parseArg(raw_args[2]) + " ";
    }

    else if (kind == "FRAC") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "\\frac{" + parseArg(raw_args[0]) + "}{" + parseArg(raw_args[1]) + "}";
    }

    else if (kind == "DEG") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return parseArg(raw_args[0]) + "^{\\circ}";
    }

    else if (kind == "ANGLE") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\angle{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "FLOOR") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\left\\lfloor " + parseArg(raw_args[0]) + "\\right\\rfloor ";
    }

    else if (kind == "CEIL") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\left\\lceil " + parseArg(raw_args[0]) + "\\right\\rceil ";
    }

    else if (kind == "DERIV") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "\\frac{d" + parseArg(raw_args[0]) + "}{d" + parseArg(raw_args[1]) + "}";
    }

    else if (kind == "DDX") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "\\frac{d}{d" + parseArg(raw_args[1]) + "}\\left(" + parseArg(raw_args[0]) + "\\right)";
    }

    else if (kind == "PDERIV") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "\\frac{\\partial " + parseArg(raw_args[0]) + "}{\\partial " + parseArg(raw_args[1]) + "}";
    }

    else if (kind == "PDDX") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "\\frac{\\partial}{\\partial " + parseArg(raw_args[1]) + "}\\left(" + parseArg(raw_args[0]) + "\\right)";
    }

    else if (kind == "BINOM") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "\\binom{" + parseArg(raw_args[0]) + "}{" + parseArg(raw_args[1]) + "}";
    }

    else if (kind == "ALTCHOOSE") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "{^ {" + parseArg(raw_args[0]) + "} C_{" + parseArg(raw_args[1]) + "}}";
    }

    else if (kind == "PERM") {
        if (raw_args.size() != 2) {
            throw std::runtime_error(function_name + " expects 2 arguments");
        }

        return "{^ {" + parseArg(raw_args[0]) + "} P_{" + parseArg(raw_args[1]) + "}}";
    }

    else if (kind == "VEC") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\vec{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "HAT") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\hat{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "OVERLINE") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\overline{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "UNDERLINE") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\underline{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "TILDE") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\tilde{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "DOT") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\dot{" + parseArg(raw_args[0]) + "}";
    }

    else if (kind == "DDOT") {
        if (raw_args.size() != 1) {
            throw std::runtime_error(function_name + " expects 1 argument");
        }

        return "\\ddot{" + parseArg(raw_args[0]) + "}";
    }

    throw std::runtime_error("Unknown special function: " + function_name);
}

std::string matrixToLaTeX(const std::string& op_name, const std::string& matrix_body) {
    std::string env_name = op_name;

    std::vector<std::string> rows = splitTopLevel(matrix_body, ';');
    std::vector<std::string> latex_rows;

    std::size_t expected_cols = 0;

    for (std::string row : rows) {
        std::vector<std::string> entries = splitTopLevel(row, ',');

        if (expected_cols == 0) {
            expected_cols = entries.size();
        } else if (entries.size() != expected_cols) {
            throw std::runtime_error("Matrix rows must have the same number of entries");
        }

        std::vector<std::string> parsed_entries;
        for (const std::string& entry : entries) {
            parsed_entries.push_back(naturalSegmentToLaTeX(trim(entry)));
        }

        latex_rows.push_back(joinVector(parsed_entries, " & "));
    }

    return "\\begin{" + env_name + "}" + joinVector(latex_rows, " \\\\ ") + "\\end{" + env_name + "}";
}

std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> lines;
    std::string current;

    for (char c : s) {
        if (c == '\n') {
            if (!trim(current).empty()) lines.push_back(trim(current));
            current.clear();
        } else {
            current += c;
        }
    }

    if (!trim(current).empty()) {
        lines.push_back(trim(current));
    }

    return lines;
}

std::vector<std::string> splitListItems(const std::string& body) {
    std::vector<std::string> items;
    std::vector<std::string> lines = splitLines(body);

    std::string current;
    int depth = 0;

    for (const std::string& line : lines) {
        std::string t = trim(line);
        if (t.empty()) {
            continue;
        }

        if (!current.empty()) {
            current += "\n";
        }
        current += t;

        for (char c : t) {
            if (c == '(') {
                ++depth;
            } else if (c == ')'){
                --depth;
            }
        }

        if (depth == 0) {
            items.push_back(current);
            current.clear();
        }
    }

    if (!trim(current).empty()) {
        items.push_back(current);
    }

    return items;
}

std::string listToLaTeX(const std::string& kind, const std::string& body);

std::string listTextToLaTeX(const std::string& input) {
    std::string out;

    for (std::size_t i = 0; i < input.size();) {
        if (std::isalpha(static_cast<unsigned char>(input[i]))) {
            std::size_t start = i;

            while (i < input.size() && isWordChar(input[i])) {
                ++i;
            }

            std::string name = input.substr(start, i - start);

            if (SPECIAL_FUNCTIONS.count(name) && i < input.size() && input[i] == '(') {
                std::size_t close = findMatchingParen(input, i);

                if (close != std::string::npos) {
                    std::string body = input.substr(i + 1, close - i - 1);
                    std::string kind = SPECIAL_FUNCTIONS.at(name);

                    if (kind == "BULLETS" || kind == "NUMLIST" || kind == "PARTS" || kind == "ROMANLIST") {
                        if (!out.empty() && out.back() != '\n') {
                            out += "\n";
                        }
                    
                        out += listToLaTeX(kind, body);
                    
                        if (!out.empty() && out.back() != '\n') {
                            out += "\n";
                        }
                        i = close + 1;
                        continue;
                    }

                    if (kind == "DISPLAY") {
                        out += "\\[\n" + naturalSegmentToLaTeX(trim(body)) + "\n\\]";
                        i = close + 1;
                        continue;
                    }
                }
            }

            out += escapeLaTeXText(name);
            continue;
        }

        std::size_t len = utf8CharLen(static_cast<unsigned char>(input[i]));
        out += escapeLaTeXText(input.substr(i, len));
        i += len;
    }

    return out;
}

std::string listItemToLaTeX(const std::string& item) {
    std::vector<NaturalChunk> chunks = spliceNaturalText(item);
    std::string out;

    for (auto& chunk : chunks) {
        if (chunk.kind == NaturalChunkKind::Text) {
            out += listTextToLaTeX(chunk.text);
        } else if (chunk.kind == NaturalChunkKind::InlineMath) {
            out += "$" + naturalSegmentToLaTeX(chunk.text) + "$";
        } else if (chunk.kind == NaturalChunkKind::DisplayMath) {
            std::string parsed = naturalSegmentToLaTeX(chunk.text);

            if (parsed.find("\\begin{itemize}") != std::string::npos || parsed.find("\\begin{enumerate}") != std::string::npos) {
                out += parsed;
            } else {
                out += "\\[" + parsed + "\\]";
            }
        } else if (chunk.kind == NaturalChunkKind::TeX) {
            out += fuseTeXBody(chunk.text);
        } else if (chunk.kind == NaturalChunkKind::RawTeX) {
            out += chunk.text;
        }
    }

    return out;
}

std::string listToLaTeX(const std::string& kind, const std::string& body) {
    std::vector<std::string> lines = splitListItems(body);

    std::string begin;
    if (kind == "BULLETS") {
        begin = "\\begin{itemize}";
    } else if (kind == "NUMLIST") {
        begin = "\\begin{enumerate}";
    } else if (kind == "PARTS") {
        begin = "\\begin{enumerate}[label=(\\alph*)]";
    } else if (kind == "ROMANLIST") {
        begin = "\\begin{enumerate}[label=(\\roman*)]";
    } else {
        throw std::runtime_error("Unknown list type");
    }

    std::string out = "\n" + begin + "\n";

    for (const std::string& line : lines) {
        out += "\\item " + listItemToLaTeX(line) + "\n";
    }

    if (kind == "BULLETS") {
        out += "\\end{itemize}";
    } else {
        out += "\\end{enumerate}";
    }

    return out;
}

std::string casesToLaTeX(const std::string& body) {
    std::vector<std::string> lines = splitLines(body);

    std::string out = "\\begin{cases}\n";

    for (const std::string& line : lines) {
        std::vector<std::string> parts = splitTopLevel(line, ',');

        if (parts.size() == 1) {
            out += naturalSegmentToLaTeX(trim(parts[0])) + " \\\\\n";
        } else {
            std::string lhs = naturalSegmentToLaTeX(trim(parts[0]));
            std::string rhs = naturalSegmentToLaTeX(trim(parts[1]));

            out += lhs + " & " + rhs + " \\\\\n";
        }
    }

    out += "\\end{cases}";
    return out;
}

std::string convertMathWord(const std::string& word) {
    auto findInMap = [&](const std::unordered_map<std::string, std::string>& mp) -> std::string {
        auto it = mp.find(word);
        if (it == mp.end()) {
            return "";
        }
        return it->second;
    };

    std::string converted;

    converted = findInMap(MATHBB_LETTERS);
    if (!converted.empty()) {
        return converted;
    }

    converted = findInMap(GREEK_LETTERS);
    if (!converted.empty()) {
        return converted;
    }

    converted = findInMap(SIMPLE_OPERATORS);
    if (!converted.empty()) {
        return converted;
    }

    converted = findInMap(OPERATORS);
    if (!converted.empty()) {
        return converted;
    }

    converted = findInMap(ALIAS_COMMANDS);
    if (!converted.empty()) {
        return converted;
    }

    return word;
}

std::string convertSpecialFunctions(const std::string& input) {
    std::string out;

    for (std::size_t i = 0; i < input.size();) {
        // Already-generated LaTeX command, so do not parse the command name again
        if (input[i] == '\\') {
            out += input[i];
            ++i;

            while (i < input.size() && std::isalpha(static_cast<unsigned char>(input[i]))) {
                out += input[i];
                ++i;
            }

            continue;
        }

        if (std::isalpha(static_cast<unsigned char>(input[i]))) {
            std::size_t start = i;
            while (i < input.size() && isWordChar(input[i])) {
                ++i;
            }

            std::string name = input.substr(start, i - start);

            if (SPECIAL_FUNCTIONS.count(name) && i < input.size() && input[i] == '(') {
                std::size_t close = findMatchingParen(input, i);
                if (close != std::string::npos) {
                    std::string body = input.substr(i + 1, close - i - 1);

                    std::string kind = SPECIAL_FUNCTIONS.at(name);

                    if (kind == "BULLETS" || kind == "NUMLIST" || kind == "PARTS" || kind == "ROMANLIST") {
                        out += listToLaTeX(kind, body);
                    } else if (kind == "CASES") {
                        out += casesToLaTeX(body);
                    } else if (kind == "MATRIX" || kind == "PMATRIX" || kind == "BMATRIX" || kind == "VMATRIX") {
                        out += matrixToLaTeX(name, body);
                    } else {
                        out += specialFunctionToLaTeX(name, splitTopLevel(body, ','));
                    }

                    i = close + 1;
                    continue;
                }
            }

            out += convertMathWord(name);
            continue;
        }

        std::string op = matchOperatorAt(input, i);

        if (!op.empty()) {
            out += OPERATORS.at(op);
            i += op.size();
            continue;
        }

        std::size_t len = utf8CharLen(static_cast<unsigned char>(input[i]));
        out.append(input, i, len);
        i += len;
    }

    return out;
}

}