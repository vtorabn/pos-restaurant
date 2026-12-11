#include "Menu.h"
#include <algorithm>
#include <cctype>
#include "Exceptions.h"
#include "Util.h"

static std::string lower(std::string s) {  // chỉ đổi chữ cái ASCII, byte tiếng Việt giữ nguyên
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

const MenuItem* Menu::find(const std::string& id) const {
    auto it = std::find_if(items.begin(), items.end(), [id](const auto& p) { return p->getId() == id; });
    return it == items.end() ? nullptr : it->get();
}

const MenuItem& Menu::get(const std::string& id) const {
    const MenuItem* p = find(id);
    if (!p) throw NotFound("Không có món mã " + id);
    return *p;
}

std::vector<const MenuItem*> Menu::list() const {
    std::vector<const MenuItem*> v;
    for (const auto& it : items) v.push_back(it.get());
    return v;
}

std::vector<const MenuItem*> Menu::search(const std::string& keyword) const {
    std::vector<const MenuItem*> v;
    for (const auto& it : items)
        if (lower(it->getName()).find(lower(keyword)) != std::string::npos) v.push_back(it.get());
    return v;
}

std::vector<const MenuItem*> Menu::sortedByPrice() const {
    std::vector<const MenuItem*> v = list();
    std::sort(v.begin(), v.end(), [](const MenuItem* a, const MenuItem* b) { return a->unitPrice() < b->unitPrice(); });
    return v;
}

void Menu::load(const std::string& path) {
    std::vector<std::unique_ptr<MenuItem>> loaded;
    for (const auto& f : readCsv(path, 6)) {
        auto item = MenuItemFactory::create(f[0], f[1], f[2], Money{parseNumber<long long>(f[3])}, f[4]);
        if (f[5] != "-")
            for (const auto& kv : split(f[5], ',')) {
                Row p = split(kv, '=');
                if (p.size() != 2) throw FileError("Công thức sai định dạng: " + kv);
                item->addIngredient(p[0], parseNumber<int>(p[1]));
            }
        for (const auto& old : loaded)
            if (old->getId() == item->getId()) throw FileError("Mã món bị trùng: " + item->getId());
        loaded.push_back(std::move(item));
    }
    items.swap(loaded);
}
