module;
#include <algorithm>
#include <optional>
#include <iostream>
#include <string>
#include <vector>
#include <cstddef>
module tamagotchi.inventory;
namespace tama {
    Inventory::Inventory() {
        shop_ = {
            {"apple", "Яблоко", "съел яблоко", ItemType::Food, 8, 18, 0},
            {"fish", "Рыбка", "съел рыбку", ItemType::Food, 15, 32, 0},
            {"cake", "Пирог", "съел кусочек пирога", ItemType::Food, 22, 20, 0},
            {"ball", "Мячик", "поиграл с мячиком", ItemType::Toy, 18, 22, 0, 10, 10},
            {"yarn", "Клубок", "распутал клубок", ItemType::Toy, 12, 16, 0, 5, 5},
            {"medicine", "Аптечка", "получил лекарство из аптечки", ItemType::Medicine, 25, 40, 0, 3, 3},
            {"soap", "Шампунь", "искупался с шампунем", ItemType::Cleaning, 15, 45, 0, 5, 5},
            {"star", "Жетон", "получил памятный жетон", ItemType::Special, 50, 5, 0},
            {"meal", "Обед", "съел обед", ItemType::Food, 24, 55, 0},
            {"disc", "Фрисби", "поймал фрисби", ItemType::Toy, 26, 38, 0, 15, 15},
            {"bandage", "Бинт", "получил свежую повязку", ItemType::Medicine, 9, 15, 0},
            {"foam", "Пена", "искупался в пене", ItemType::Cleaning, 25, 75, 0, 8, 8}
        };
        add(shop_[0], 3);
        add(shop_[1]);
        add(shop_[3]);
        add(shop_[6]);
        add(shop_[5]);
    }

    const std::vector<Item> &Inventory::items() const { return items_; }
    const std::vector<Item> &Inventory::shop() const { return shop_; }

    void Inventory::add(const Item &i, int q) {
        if (q <= 0)return;
        auto it = std::find_if(items_.begin(), items_.end(), [&](const Item &x) { return x.id == i.id; });
        if (it == items_.end()) {
            items_.push_back(i);
            items_.back().quantity = q;
        } else it->quantity += q;
    }

    bool Inventory::buy(std::size_t n, int &coins) {
        if (n >= shop_.size() || coins < shop_[n].price)return false;
        coins -= shop_[n].price;
        add(shop_[n]);
        return true;
    }


    bool Inventory::use(std::size_t n, Pet &p, const NeedsSystem &needs) {
        if (n >= items_.size() || items_[n].quantity <= 0 || p.sleeping()) {
            return false;
        }

        Item &i = items_[n];
        bool used = false;

        switch (i.type) {
            case ItemType::Food:
                used = needs.feed(p, i.power);
                if (used && i.id == "cake") p.apply(0, 12, 0, 0, 0);
                break;

            case ItemType::Toy:
                used = needs.play(p, i.power);
                break;

            case ItemType::Medicine:
                used = needs.heal(p, i.power);
                break;

            case ItemType::Cleaning:
                used = needs.clean(p, i.power);
                break;

            case ItemType::Special:
                if (p.stats().happiness < 100) {
                    p.apply(0, i.power, 0, 0, 0);
                    p.addExperience(10);
                    p.addAction();
                    used = true;
                }
                break;
        }

        if (!used) return false;

        if (--i.remaining == 0) {
            if (--i.quantity == 0) items_.erase(items_.begin() + n);
            else i.remaining = i.capacity;
        }
        return true;
    }


    namespace {
        void describe(std::ostream &out, const Item &item) {
            out << item.name << " — ";
            switch (item.type) {
                case ItemType::Food: out << "сытость";
                    break;
                case ItemType::Toy:
                case ItemType::Special: out << "счастье";
                    break;
                case ItemType::Medicine: out << "здоровье";
                    break;
                case ItemType::Cleaning: out << "чистота";
                    break;
            }
            out << " +" << item.power;
            if (item.id == "cake") out << ", счастье +15";
            if (item.id == "star") out << ", опыт +10";
        }
    }

    std::vector<std::size_t> Inventory::print(std::ostream &out, std::optional<ItemType> filter) const {
        std::vector<std::size_t> selection;
        if (!filter) out << "\nИНВЕНТАРЬ\n";
        for (auto type: {
                 ItemType::Food, ItemType::Toy, ItemType::Cleaning,
                 ItemType::Medicine, ItemType::Special
             }) {
            if (filter && type != *filter) continue;
            bool first = true;
            for (std::size_t n = 0; n < items_.size(); ++n) {
                const auto &item = items_[n];
                if (item.type != type) continue;
                if (first) out << '\n' << itemTypeName(type) << '\n';
                first = false;
                selection.push_back(n);
                out << selection.size() << ". ";
                describe(out, item);
                out << " ×" << item.quantity;
                if (item.capacity > 1) out << " [" << item.remaining << '/' << item.capacity << ']';
                out << '\n';
            }
        }
        return selection;
    }

    void Inventory::printShop(std::ostream &out) const {
        out << "\nМАГАЗИН • базовые эффекты\n";
        for (std::size_t n = 0; n < shop_.size(); ++n) {
            out << n + 1 << ". ";
            describe(out, shop_[n]);
            if (shop_[n].capacity > 1) out << " | Использований: " << shop_[n].capacity;
            out << " | Цена: " << coinAmount(shop_[n].price) << '\n';
        }
    }

    void Inventory::restoreItems(const std::vector<Item> &items) {
        items_.clear();
        for (const auto &item: items) add(item, item.quantity);
    }
}
