#include "CommandRegistry.h"

#include <sstream>
#include <stdexcept>

#include "Exceptions.h"
#include "StringUtil.h"

void CommandRegistry::add(const std::string& name, const std::string& usage, const std::string& help,
                          std::size_t minArgs, Handler handler) {
    if (name.empty() || !handler) throw std::logic_error("CommandRegistry::add: tên hoặc handler rỗng");
    if (has(name)) throw std::logic_error("CommandRegistry::add: lệnh '" + name + "' đã tồn tại");
    entries_.push_back({name, usage, help, minArgs, handler});
}

bool CommandRegistry::has(const std::string& name) const {
    for (const Entry& e : entries_) {
        if (e.name == name) return true;
    }
    return false;
}

void CommandRegistry::execute(const std::string& line, std::ostream& out) const {
    std::istringstream in(line);  // tách dòng thành các từ (Bài 8)
    std::vector<std::string> tokens;
    std::string token;
    while (in >> token) tokens.push_back(token);
    if (tokens.empty()) return;

    const std::string name = toLower(tokens[0]);
    for (const Entry& e : entries_) {
        if (e.name != name) continue;
        const std::vector<std::string> args(tokens.begin() + 1, tokens.end());
        if (args.size() < e.minArgs) throw InvalidDataException("thiếu tham số. Cú pháp: " + e.usage);
        e.handler(args, out);
        return;
    }
    throw NotFoundException("lệnh (gõ 'help' để xem danh sách)", tokens[0]);
}

void CommandRegistry::printHelp(std::ostream& out) const {
    for (const Entry& e : entries_) out << "  " << e.usage << "\n      " << e.help << '\n';
}
