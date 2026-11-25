#include "MenuCommands.h"

#include "Exceptions.h"
#include "SalesReport.h"
#include "StringUtil.h"

static void printItems(std::ostream& out, const std::vector<const MenuItem*>& items) {
    if (items.empty()) {
        out << "  (không có món phù hợp)\n";
        return;
    }
    for (const MenuItem* item : items) out << "  " << item->describe() << '\n';  // gọi ảo qua con trỏ lớp cơ sở
}

static std::string joinArgs(const std::vector<std::string>& args) {
    std::string text;
    for (std::size_t i = 0; i < args.size(); ++i) text += (i ? " " : "") + args[i];
    return text;
}

static ItemKind parseKind(const std::string& text) {
    const std::string t = toLower(text);
    if (t == "food") return ItemKind::Food;
    if (t == "drink") return ItemKind::Drink;
    if (t == "combo") return ItemKind::Combo;
    throw InvalidDataException("loại món phải là food, drink hoặc combo, nhận '" + text + "'");
}

static Money parseMoneyArg(const std::string& text, const std::string& field) {
    const long long v = parseLong(text, field);
    if (v < 0) throw InvalidDataException(field + " không được âm");
    return Money(v);
}

void MenuCommands::registerOn(CommandRegistry& registry) {
    registry.add("menu", "menu", "Xem toàn bộ thực đơn", 0, [&](const std::vector<std::string>&, std::ostream& out) {
        out << "Thực đơn (" << menu_.size() << " món):\n";
        for (const auto& item : menu_.items()) out << "  " << item->describe() << '\n';  // gọi ảo (đa hình)
    });
    registry.add("search", "search <từ khóa>", "Tìm món theo tên (không phân biệt hoa/thường với ASCII)", 1,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     printItems(out, menu_.searchByName(joinArgs(args)));
                 });
    registry.add("filter", "filter <food|drink|combo>", "Lọc món theo loại", 1,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     printItems(out, menu_.filterByKind(parseKind(args[0])));
                 });
    registry.add("price", "price <min> <max>", "Lọc món theo khoảng giá (VND)", 2,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     printItems(out, menu_.filterByPriceRange(parseMoneyArg(args[0], "min"),
                                                              parseMoneyArg(args[1], "max")));
                 });
    registry.add("sort", "sort <price|name> [desc]", "Sắp xếp thực đơn", 1,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const std::string key = toLower(args[0]);
                     const bool desc = args.size() > 1 && toLower(args[1]) == "desc";
                     if (key == "price") printItems(out, menu_.sortedByPrice(!desc));
                     else if (key == "name") printItems(out, menu_.sortedByName());
                     else throw InvalidDataException("khóa sắp xếp phải là price hoặc name");
                 });
    registry.add("report", "report [N]", "Báo cáo doanh thu và top-N món bán chạy từ bills.csv", 0,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const int n = args.empty() ? 3 : parseInt(args[0], "N");
                     if (n < 0 || n > 100) throw InvalidDataException("N phải trong [0,100]");
                     const SalesReport report(billSource_());
                     out << "Số hóa đơn: " << report.billCount() << "   Doanh thu: " << report.totalRevenue()
                         << "   Tổng giảm giá: " << report.totalDiscount() << '\n';
                     const auto top = report.topItems(n);
                     if (top.empty()) out << "  (chưa có dữ liệu bán hàng)\n";
                     int rank = 1;
                     for (const auto& s : top) {
                         out << "  #" << rank << " " << s.itemName << " (" << s.itemId << "): " << s.quantity
                             << " phần, " << s.revenue << '\n';
                         ++rank;
                     }
                 });
}
