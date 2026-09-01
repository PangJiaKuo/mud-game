#include "Player.h"
#include <iostream>

void Player::modifyHealth(int delta) {
    health += delta;
    if (health > maxHealth) health = maxHealth;
    if (health < 0) health = 0;
}

void Player::consumeSanity(int amount) {
    sanity -= amount;
    if (sanity < 0) sanity = 0;
}

void Player::addSanity(int amount) {
    sanity += amount;
    if (sanity > maxSanity) sanity = maxSanity;
}

void Player::addItem(std::shared_ptr<Item> item) {
    inventory[item->getId()] = item;
    std::cout << "[获得] " << item->getName() << " (" << item->getId() << ")\n";
}

void Player::addItemSilently(std::shared_ptr<Item> item) {
    inventory[item->getId()] = item;
}

void Player::clearInventory() {
    inventory.clear();
}

std::shared_ptr<Item> Player::removeItem(const std::string& itemId) {
    auto it = inventory.find(itemId);
    if (it != inventory.end()) {
        auto ptr = it->second;
        inventory.erase(it);
        return ptr;
    }
    return nullptr;
}

std::shared_ptr<Item> Player::getItem(const std::string& itemId) const {
    auto it = inventory.find(itemId);
    return (it != inventory.end()) ? it->second : nullptr;
}

bool Player::hasItem(const std::string& itemId) const {
    return inventory.find(itemId) != inventory.end();
}

void Player::showInventory() const {
    std::cout << "\n--- 背包物品 ---\n";
    if (inventory.empty()) {
        std::cout << "(空无一物)\n";
        return;
    }
    for (const auto& [id, item] : inventory) {
        std::cout << "- " << item->getName() << " [" << id << "]: "
                  << item->getDescription() << "\n";
    }
}

void Player::showStatus() const {
    std::cout << "\n[角色状态] 生命值 (HP): " << health << "/" << maxHealth
              << " | 火把亮度 (Sanity): " << sanity << "/" << maxSanity << "\n";
}