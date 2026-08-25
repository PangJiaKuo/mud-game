#ifndef ITEM_H
#define ITEM_H

#include <string>
#include <iostream>
#include <functional>
#include <utility>

enum class ItemType {
    NORMAL,
    KEY,
    CONSUMABLE,
    CLUE
};

class Item {
protected:
    std::string id;
    std::string name;
    std::string description;
    ItemType type;

public:
    Item(std::string id, std::string name, std::string description, ItemType type = ItemType::NORMAL)
        : id(std::move(id)), name(std::move(name)), description(std::move(description)), type(type) {}

    virtual ~Item() = default;

    std::string getId() const { return id; }
    std::string getName() const { return name; }
    std::string getDescription() const { return description; }
    ItemType getType() const { return type; }

    virtual void use() {
        std::cout << "你拿着 " << name << "，但目前不知道该用在何处。\n";
    }
};

class KeyItem : public Item {
private:
    std::string targetExitId;

public:
    KeyItem(std::string id, std::string name, std::string description, std::string targetExitId)
        : Item(std::move(id), std::move(name), std::move(description), ItemType::KEY), targetExitId(std::move(targetExitId)) {}

    std::string getTargetExitId() const { return targetExitId; }
};

class ConsumableItem : public Item {
private:
    int healthBonus;
    int sanityBonus;

public:
    ConsumableItem(std::string id, std::string name, std::string description, int hp, int san)
        : Item(std::move(id), std::move(name), std::move(description), ItemType::CONSUMABLE), healthBonus(hp), sanityBonus(san) {}

    int getHealthBonus() const { return healthBonus; }
    int getSanityBonus() const { return sanityBonus; }
};

class ClueItem : public Item {
private:
    std::string readText;

public:
    ClueItem(std::string id, std::string name, std::string description, std::string readText)
        : Item(std::move(id), std::move(name), std::move(description), ItemType::CLUE), readText(std::move(readText)) {}

    std::string getReadText() const { return readText; }
};

// 物品合成配方的哈希计算器
struct RecipeHasher {
    std::size_t operator()(const std::pair<std::string, std::string>& p) const {
        return std::hash<std::string>()(p.first) ^ (std::hash<std::string>()(p.second) << 1);
    }
};

#endif // ITEM_H