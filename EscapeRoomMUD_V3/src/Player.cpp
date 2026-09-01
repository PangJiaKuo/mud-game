// Player.cpp

#include "Player.h"

#include <iostream>
#include <utility>


void Player::modifyHealth(int delta) {
    health += delta;

    // HP 始终保持在 [0, maxHealth] 范围内。
    if (health < 0) {
        health = 0;
    } else if (health > maxHealth) {
        health = maxHealth;
    }
}


void Player::consumeSanity(int amount) {
    // 不允许因为异常的负数参数反向增加 Sanity。
    if (amount <= 0) {
        return;
    }

    sanity -= amount;

    if (sanity < 0) {
        sanity = 0;
    }
}


void Player::addSanity(int amount) {
    // 正数用于恢复 Sanity。
    if (amount <= 0) {
        return;
    }

    sanity += amount;

    if (sanity > maxSanity) {
        sanity = maxSanity;
    }
}


void Player::addItem(
    std::shared_ptr<Item> item)
{
    if (!item) {
        return;
    }

    const std::string itemId = item->getId();

    inventory[itemId] = std::move(item);

    const auto it = inventory.find(itemId);

    if (it != inventory.end() && it->second) {
        std::cout
            << "[获得] "
            << it->second->getName()
            << " ("
            << itemId
            << ")\n";
    }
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

    auto item = std::move(it->second);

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


void Player::showInventory() const {
    std::cout
        << "\n--- 背包物品 ---\n";

    if (inventory.empty()) {
        std::cout
            << "(空无一物)\n";
        return;
    }

    for (const auto& [id, item] : inventory) {
        if (!item) {
            continue;
        }

        std::cout
            << "- "
            << item->getName()
            << " ["
            << id
            << "]: "
            << item->getDescription()
            << "\n";
    }
}


void Player::showStatus() const {
    std::cout
        << "\n[角色状态] "
        << "生命值 (HP): "
        << health
        << "/"
        << maxHealth
        << " | 火把亮度 (Sanity): "
        << sanity
        << "/"
        << maxSanity
        << "\n";
}