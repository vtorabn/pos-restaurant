#pragma once
// Cây lớp thực đơn: MenuItem (trừu tượng) -> Food / Drink / Combo.
#include <memory>
#include <string>
#include <vector>

#include "Money.h"

namespace pos
{

    enum class ItemKind
    {
        Food,
        Drink,
        Combo
    };
    std::string toString(ItemKind kind);

    struct IngredientRequirement
    {
        std::string name; // khóa nguyên liệu, ví dụ "thit bo"
        int quantity = 0; // > 0
    };

    // Lớp cơ sở đa hình. Có hàm hủy ảo; cấm sao chép để tránh slicing.
    class MenuItem
    {
    public:
        MenuItem(std::string id, std::string name);
        virtual ~MenuItem() = default;
        MenuItem(const MenuItem &) = delete;
        MenuItem &operator=(const MenuItem &) = delete;

        const std::string &id() const noexcept { return id_; }
        const std::string &name() const noexcept { return name_; }

        virtual ItemKind kind() const = 0;
        virtual Money price() const = 0;                                    // giá bán hiện hành
        virtual std::vector<IngredientRequirement> ingredients() const = 0; // nguyên liệu cho 1 phần
        virtual std::string describe() const = 0;

    private:
        std::string id_;
        std::string name_;
    };

    // Kiểm tra danh sách nguyên liệu: tên không rỗng, số lượng > 0.
    void validateRecipe(const std::vector<IngredientRequirement> &recipe);

    class Food final : public MenuItem
    {
    public:
        Food(std::string id, std::string name, Money price, int spiceLevel, int prepMinutes,
             std::vector<IngredientRequirement> recipe);
        ItemKind kind() const override { return ItemKind::Food; }
        Money price() const override { return price_; }
        std::vector<IngredientRequirement> ingredients() const override { return recipe_; }
        std::string describe() const override;
        int spiceLevel() const noexcept { return spiceLevel_; }
        int prepMinutes() const noexcept { return prepMinutes_; }

    private:
        Money price_;
        int spiceLevel_;  // 0..3
        int prepMinutes_; // 1..120
        std::vector<IngredientRequirement> recipe_;
    };

    enum class DrinkSize
    {
        S,
        M,
        L
    };
    std::string toString(DrinkSize size);
    DrinkSize parseDrinkSize(const std::string &text); // "S"|"M"|"L" (không phân biệt hoa/thường)
    Money sizeSurcharge(DrinkSize size);               // S:0, M:5.000, L:10.000 (quyết định thiết kế)

    class Drink final : public MenuItem
    {
    public:
        Drink(std::string id, std::string name, Money basePrice, DrinkSize size,
              std::vector<IngredientRequirement> recipe);
        ItemKind kind() const override { return ItemKind::Drink; }
        Money price() const override { return basePrice_ + sizeSurcharge(size_); }
        std::vector<IngredientRequirement> ingredients() const override { return recipe_; }
        std::string describe() const override;
        DrinkSize size() const noexcept { return size_; }

    private:
        Money basePrice_;
        DrinkSize size_;
        std::vector<IngredientRequirement> recipe_;
    };

    // Combo: tập hợp món thành phần (aggregation, KHÔNG sở hữu) kèm giảm giá 0..50%.
    // Thành phần phải sống lâu hơn Combo (Menu sở hữu tất cả món nên điều này được bảo đảm).
    class Combo final : public MenuItem
    {
    public:
        Combo(std::string id, std::string name, std::vector<const MenuItem *> components, int discountPercent);
        ItemKind kind() const override { return ItemKind::Combo; }
        Money price() const override;
        std::vector<IngredientRequirement> ingredients() const override; // gom từ thành phần
        std::string describe() const override;
        int discountPercent() const noexcept { return discountPercent_; }
        const std::vector<const MenuItem *> &components() const noexcept { return components_; }

    private:
        std::vector<const MenuItem *> components_;
        int discountPercent_;
    };

} // namespace pos
