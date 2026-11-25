#include "test_utils.hpp"

#include "MenuItemFactory.h"
#include "PromotionFactory.h"

int main() {
    Menu menu = makeMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F02"), 4);

    PercentPromotion percent("P10", 10);
    FixedAmountPromotion fixed("F50", Money(50000), Money(300000));
    BuyNGetOnePromotion buy3("B3", "F02", 3);
    check(percent.discount(order) == Money(20000), "khuyen mai phan tram giam 10%");
    check(fixed.discount(order) == Money(0), "khuyen mai co dinh chua dat chi tieu toi thieu");
    check(buy3.discount(order) == Money(50000), "khuyen mai mua 3 tang 1");

    const IPromotion* strategies[] = {&percent, &fixed, &buy3};
    Money all;
    for (const IPromotion* promotion : strategies) all += promotion->discount(order);
    check(all == Money(70000), "goi discount da hinh qua lop co so IPromotion");

    PromotionFactory factory;
    factory.add("percent", "GIAM10", 10, 0, "");
    factory.add("FIXED", "GIAM50K", 50000, 200000, "");
    factory.add("BUYNGET1", "MUA3", 3, 0, "F02");
    check(factory.codes().size() == 3, "Factory luu 3 ma khuyen mai");
    check(factory.get("GIAM10").discount(order) == Money(20000), "Factory tao dung policy");

    bool caught = false;
    try { factory.get("KHONGCO"); }
    catch (const InvalidPromotionException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "ma khuyen mai khong ton tai bi tu choi");

    caught = false;
    try { factory.add("PERCENT", "GIAM10", 5, 0, ""); }
    catch (const InvalidPromotionException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "Factory tu choi ma trung");

    caught = false;
    try { factory.add("PERCENT", "BAD", 150, 0, ""); }
    catch (const InvalidPromotionException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "Factory tu choi phan tram tren 100");

    caught = false;
    try { factory.add("LAMLA", "X", 1, 0, ""); }
    catch (const InvalidPromotionException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "Factory tu choi loai khuyen mai la");
    check(factory.codes().size() == 3, "them khuyen mai loi thi Factory khong doi");

    Menu empty;
    caught = false;
    try { MenuItemFactory::create({"SOUP", "S1", "Canh", "1000", "0", "5", ""}, empty); }
    catch (const InvalidDataException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "MenuItemFactory tu choi loai mon la");

    caught = false;
    try { MenuItemFactory::create({"COMBO", "C1", "Cb", "", "10", "NOPE", ""}, empty); }
    catch (const NotFoundException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "MenuItemFactory bao loi khi combo thieu mon thanh phan");

    caught = false;
    try { parseIngredients("bun:abc"); }
    catch (const InvalidDataException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "parseIngredients tu choi so luong sai dinh dang");
    check(parseIngredients("bun:1;ga:2").size() == 2, "parseIngredients doc nhieu nguyen lieu");
    return finishTest("test_promotion");
}
