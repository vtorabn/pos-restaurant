#include "MenuItem.h"

#include <algorithm>
#include <map>
#include <numeric>
#include <sstream>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos
{

    std::string toString(ItemKind kind)
    {
        switch (kind)
        {
        case ItemKind::Food:
            return "Food";
        case ItemKind::Drink:
            return "Drink";
        case ItemKind::Combo:
            return "Combo";
        }
        return "?";
    }

    MenuItem::MenuItem(std::string id, std::string name) : id_(std::move(id)), name_(std::move(name))
    {
        if (util::trim(id_).empty())
            throw InvalidDataException("mã món rỗng");
        if (util::trim(name_).empty())
            throw InvalidDataException("tên món rỗng (mã " + id_ + ")");
    }

    void validateRecipe(const std::vector<IngredientRequirement> &recipe)
    {
        for (const auto &req : recipe)
        {
            if (util::trim(req.name).empty())
                throw InvalidDataException("tên nguyên liệu rỗng");
            if (req.quantity <= 0)
            {
                throw InvalidDataException("số lượng nguyên liệu '" + req.name + "' phải > 0");
            }
        }
    }

    // ---- Food ----
    Food::Food(std::string id, std::string name, Money price, int spiceLevel, int prepMinutes,
               std::vector<IngredientRequirement> recipe)
        : MenuItem(std::move(id), std::move(name)),
          price_(price), spiceLevel_(spiceLevel), prepMinutes_(prepMinutes), recipe_(std::move(recipe))
    {
        if (spiceLevel_ < 0 || spiceLevel_ > 3)
            throw InvalidDataException("độ cay phải trong [0,3]");
        if (prepMinutes_ < 1 || prepMinutes_ > 120)
            throw InvalidDataException("thời gian chế biến phải trong [1,120] phút");
        if (price_.vnd() == 0)
            throw InvalidDataException("giá món phải > 0 (mã " + this->id() + ")");
        validateRecipe(recipe_);
    }

    std::string Food::describe() const
    {
        std::ostringstream os;
        os << "[Food ] " << id() << "  " << name() << "  " << price() << "  (cay " << spiceLevel_ << "/3, "
           << prepMinutes_ << " phút)";
        return os.str();
    }

    // ---- Drink ----
    std::string toString(DrinkSize size)
    {
        switch (size)
        {
        case DrinkSize::S:
            return "S";
        case DrinkSize::M:
            return "M";
        case DrinkSize::L:
            return "L";
        }
        return "?";
    }

    DrinkSize parseDrinkSize(const std::string &text)
    {
        const std::string t = util::toLowerAscii(util::trim(text));
        if (t == "s")
            return DrinkSize::S;
        if (t == "m")
            return DrinkSize::M;
        if (t == "l")
            return DrinkSize::L;
        throw InvalidDataException("cỡ đồ uống phải là S, M hoặc L, nhận '" + text + "'");
    }

    Money sizeSurcharge(DrinkSize size)
    {
        switch (size)
        {
        case DrinkSize::S:
            return Money(0);
        case DrinkSize::M:
            return Money(5000);
        case DrinkSize::L:
            return Money(10000);
        }
        return Money(0);
    }

    Drink::Drink(std::string id, std::string name, Money basePrice, DrinkSize size,
                 std::vector<IngredientRequirement> recipe)
        : MenuItem(std::move(id), std::move(name)), basePrice_(basePrice), size_(size), recipe_(std::move(recipe))
    {
        if (basePrice_.vnd() == 0)
            throw InvalidDataException("giá đồ uống phải > 0 (mã " + this->id() + ")");
        validateRecipe(recipe_);
    }

    std::string Drink::describe() const
    {
        std::ostringstream os;
        os << "[Drink] " << id() << "  " << name() << "  " << price() << "  (cỡ " << toString(size_) << ")";
        return os.str();
    }

    // ---- Combo ----
    Combo::Combo(std::string id, std::string name, std::vector<const MenuItem *> components, int discountPercent)
        : MenuItem(std::move(id), std::move(name)),
          components_(std::move(components)), discountPercent_(discountPercent)
    {
        if (discountPercent_ < 0 || discountPercent_ > 50)
            throw InvalidDataException("giảm giá combo phải trong [0,50]%");
        if (components_.empty())
            throw InvalidDataException("combo '" + this->id() + "' phải có ít nhất một món");
        for (const MenuItem *item : components_)
        {
            if (item == nullptr)
                throw InvalidDataException("combo chứa con trỏ rỗng");
            if (item->kind() == ItemKind::Combo)
            {
                throw InvalidDataException("combo '" + this->id() + "' không được chứa combo khác ('" + item->id() + "')");
            }
        }
    }

    Money Combo::price() const
    {
        const Money sum = std::accumulate(components_.begin(), components_.end(), Money{},
                                          [](Money acc, const MenuItem *item)
                                          { return acc + item->price(); });
        return sum - sum.percentFloor(discountPercent_);
    }

    std::vector<IngredientRequirement> Combo::ingredients() const
    {
        std::map<std::string, int> total; // map để thứ tự ổn định, dễ kiểm thử
        for (const MenuItem *item : components_)
        {
            for (const auto &req : item->ingredients())
                total[req.name] += req.quantity;
        }
        std::vector<IngredientRequirement> result;
        result.reserve(total.size());
        for (const auto &[name, qty] : total)
            result.push_back({name, qty});
        return result;
    }

    std::string Combo::describe() const
    {
        std::ostringstream os;
        os << "[Combo] " << id() << "  " << name() << "  " << price() << "  (giảm " << discountPercent_ << "%: ";
        for (std::size_t i = 0; i < components_.size(); ++i)
            os << (i ? " + " : "") << components_[i]->id();
        os << ")";
        return os.str();
    }

} // namespace pos
