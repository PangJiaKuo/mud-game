// Item.h
#ifndef ITEM_H
#define ITEM_H

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <utility>

enum class ItemType {
    NORMAL,
    KEY,
    CONSUMABLE,
    CLUE,
    TOOL
};


// ============================================================
// 基础物品
// ============================================================

class Item {
protected:
    std::string id;
    std::string name;
    std::string description;
    ItemType type;

public:
    Item(
        std::string itemId,
        std::string itemName,
        std::string itemDescription,
        ItemType itemType = ItemType::NORMAL)
        : id(std::move(itemId)),
          name(std::move(itemName)),
          description(std::move(itemDescription)),
          type(itemType) {}

    virtual ~Item() = default;


    const std::string& getId() const noexcept {
        return id;
    }

    const std::string& getName() const noexcept {
        return name;
    }

    const std::string& getDescription() const noexcept {
        return description;
    }

    ItemType getType() const noexcept {
        return type;
    }


    virtual void use() const {
        std::cout
            << "你拿着 "
            << name
            << "，但目前不知道该用在何处。\n";
    }
};


// ============================================================
// 钥匙类物品
// ============================================================

class KeyItem : public Item {
private:
    std::string targetExitId;

public:
    KeyItem(
        std::string itemId,
        std::string itemName,
        std::string itemDescription,
        std::string targetExit)
        : Item(
            std::move(itemId),
            std::move(itemName),
            std::move(itemDescription),
            ItemType::KEY),
          targetExitId(std::move(targetExit)) {}

    const std::string& getTargetExitId() const noexcept {
        return targetExitId;
    }
};


// ============================================================
// 消耗品
// ============================================================

class ConsumableItem : public Item {
private:
    int healthBonus;
    int sanityBonus;

public:
    ConsumableItem(
        std::string itemId,
        std::string itemName,
        std::string itemDescription,
        int hpBonus,
        int sanityBonusValue)
        : Item(
            std::move(itemId),
            std::move(itemName),
            std::move(itemDescription),
            ItemType::CONSUMABLE),
          healthBonus(hpBonus),
          sanityBonus(sanityBonusValue) {}

    int getHealthBonus() const noexcept {
        return healthBonus;
    }

    int getSanityBonus() const noexcept {
        return sanityBonus;
    }
};


// ============================================================
// 线索
// ============================================================

class ClueItem : public Item {
private:
    std::string readText;

public:
    ClueItem(
        std::string itemId,
        std::string itemName,
        std::string itemDescription,
        std::string clueText)
        : Item(
            std::move(itemId),
            std::move(itemName),
            std::move(itemDescription),
            ItemType::CLUE),
          readText(std::move(clueText)) {}

    const std::string& getReadText() const noexcept {
        return readText;
    }
};


// ============================================================
// 工具
// ============================================================

class ToolItem : public Item {
private:
    std::string purpose;

public:
    ToolItem(
        std::string itemId,
        std::string itemName,
        std::string itemDescription,
        std::string toolPurpose)
        : Item(
            std::move(itemId),
            std::move(itemName),
            std::move(itemDescription),
            ItemType::TOOL),
          purpose(std::move(toolPurpose)) {}

    const std::string& getPurpose() const noexcept {
        return purpose;
    }
};


// ============================================================
// 合成配方哈希
// ============================================================

struct RecipeHasher {
    std::size_t operator()(
        const std::pair<std::string, std::string>& recipe) const noexcept
    {
        const std::size_t firstHash =
            std::hash<std::string>{}(recipe.first);

        const std::size_t secondHash =
            std::hash<std::string>{}(recipe.second);

        return firstHash ^ (secondHash << 1U);
    }
};

#endif // ITEM_H