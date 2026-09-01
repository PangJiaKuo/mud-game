// Player.cpp

#include "Player.h"

#include <iostream>
#include <utility>


// ============================================================
// HP
// ============================================================

void Player::modifyHealth(
    int delta)
{
    health += delta;


    if (health < 0) {
        health = 0;
    }
    else if (health > maxHealth) {
        health = maxHealth;
    }
}


// ============================================================
// Sanity
// ============================================================

void Player::consumeSanity(
    int amount)
{
    if (amount <= 0) {
        return;
    }


    sanity -= amount;


    if (sanity < 0) {
        sanity = 0;
    }
}


void Player::addSanity(
    int amount)
{
    if (amount <= 0) {
        return;
    }


    sanity += amount;


    if (sanity > maxSanity) {
        sanity = maxSanity;
    }
}


// ============================================================
// 背包
// ============================================================

void Player::addItem(
    std::shared_ptr<Item> item)
{
    if (!item) {
        return;
    }


    const std::string itemId =
        item->getId();


    const std::string itemName =
        item->getName();


    inventory[itemId] =
        std::move(item);


    std::cout
        << "[获得] "
        << itemName
        << " ("
        << itemId
        << ")\n";
}


void Player::addItemSilently(
    std::shared_ptr<Item> item)
{
    if (!item) {
        return;
    }


    inventory[item->getId()] =
        std::move(item);
}


void Player::clearInventory() {
    inventory.clear();
}


std::shared_ptr<Item> Player::removeItem(
    const std::string& itemId)
{
    const auto it =
        inventory.find(itemId);


    if (it == inventory.end()) {
        return nullptr;
    }


    auto item =
        std::move(it->second);


    inventory.erase(it);


    return item;
}


std::shared_ptr<Item> Player::getItem(
    const std::string& itemId) const
{
    const auto it =
        inventory.find(itemId);


    if (it == inventory.end()) {
        return nullptr;
    }


    return it->second;
}


bool Player::hasItem(
    const std::string& itemId) const
{
    return inventory.find(itemId)
        != inventory.end();
}


// ============================================================
// 背包显示
// ============================================================

void Player::showInventory() const {

    std::cout
        << "\n--- 背包物品 ---\n";


    if (inventory.empty()) {
        std::cout
            << "(空无一物)\n";
        return;
    }


    for (const auto& [
             id,
             item
         ] : inventory)
    {
        if (!item) {
            continue;
        }


        std::cout
            << "- "
            << item->getName()
            << " ["
            << id
            << "]";


        switch (item->getType()) {

        case ItemType::KEY:
            std::cout
                << " <钥匙>";
            break;


        case ItemType::CONSUMABLE:
            std::cout
                << " <消耗品>";
            break;


        case ItemType::CLUE:
            std::cout
                << " <线索>";
            break;


        case ItemType::TOOL:
            std::cout
                << " <工具>";
            break;


        case ItemType::NORMAL:
        default:
            break;
        }


        std::cout
            << "\n  "
            << item->getDescription()
            << "\n";
    }
}


// ============================================================
// 状态
// ============================================================

void Player::showStatus() const {

    std::cout
        << "\n[角色状态]\n"
        << "生命值 (HP): "
        << health
        << "/"
        << maxHealth
        << "\n"
        << "精神状态 (Sanity): "
        << sanity
        << "/"
        << maxSanity
        << "\n";


    if (sanity >= 20) {
        std::cout
            << "精神状态：稳定\n";
    }
    else if (sanity >= 10) {
        std::cout
            << "精神状态：不安\n";
    }
    else if (sanity > 0) {
        std::cout
            << "精神状态：濒临崩溃\n";
    }
    else {
        std::cout
            << "精神状态：崩溃\n";
    }


    if (health >= maxHealth * 3 / 4) {
        std::cout
            << "身体状态：良好\n";
    }
    else if (health >= maxHealth / 2) {
        std::cout
            << "身体状态：受伤\n";
    }
    else if (health > 0) {
        std::cout
            << "身体状态：重伤\n";
    }
    else {
        std::cout
            << "身体状态：无法行动\n";
    }
}