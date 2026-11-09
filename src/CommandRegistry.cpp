#include "CommandRegistry.h"

#include <algorithm>
#include <ostream>
#include <sstream>
#include <stdexcept>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

void CommandRegistry::add(std::string name, std::string usage, std::string help, std::size_t minArgs,
                          Handler handler) {
    if (name.empty() || !handler) throw std::logic_error("CommandRegistry::add: tên hoặc handler rỗng");
    if (has(name)) throw std::logic_error("CommandRegistry::add: lệnh '" + name + "' đã tồn tại");
    entries_.push_back({std::move(name), std::move(usage), std::move(help), minArgs, std::move(handler)});
}

bool CommandRegistry::has(const std::string& name) const {
    return std::any_of(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.name == name; });
}

void CommandRegistry::execute(const std::string& line, std::ostream& out) const {
    std::istringstream in(line);
    std::vector<std::string> tokens;
    for (std::string token; in >> token;) tokens.push_back(std::move(token));
    if (tokens.empty()) return;

    const std::string name = util::toLowerAscii(tokens.front());
    const auto it = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.name == name; });
    if (it == entries_.end()) throw NotFoundException("lệnh (gõ 'help' để xem danh sách)", tokens.front());

    const std::vector<std::string> args(tokens.begin() + 1, tokens.end());
    if (args.size() < it->minArgs) throw InvalidDataException("thiếu tham số. Cú pháp: " + it->usage);
    it->handler(args, out);
}

void CommandRegistry::printHelp(std::ostream& out) const {
    for (const Entry& e : entries_) out << "  " << e.usage << "\n      " << e.help << '\n';
}

}  // namespace pos
