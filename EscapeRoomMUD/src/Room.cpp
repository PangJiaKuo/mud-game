#include "Room.h"
#include <iostream>

void Room::addExit(const std::string& dir, const std::string& targetId, bool locked, const std::string& keyId) {
    exits[dir] = targetId;
    isLocked[dir] = locked;
    if (locked) {
        requiredKeys[dir] = keyId;
    }
}

bool Room::isExitLocked(const std::string& dir) const {
    auto it = isLocked.find(dir);
    return (it != isLocked.end()) ? it->second : false;
}

std::string Room::getExitKeyId(const std::string& dir) const {
    auto it = requiredKeys.find(dir);
    return (it != requiredKeys.end()) ? it->second : "";
}

bool Room::unlockExit(const std::string& dir) {
    if (isLocked.count(dir)) {
        isLocked[dir] = false;
        return true;
    }
    return false;
}

std::string Room::getExit(const std::string& dir) const {
    auto it = exits.find(dir);
    return (it != exits.end()) ? it->second : "";
}

void Room::addItem(std::shared_ptr<Item> item) {
    items[item->getId()] = item;
}

std::shared_ptr<Item> Room::removeItem(const std::string& itemId) {
    auto it = items.find(itemId);
    if (it != items.end()) {
        auto ptr = it->second;
        items.erase(it);
        return ptr;
    }
    return nullptr;
}

std::shared_ptr<Item> Room::getItem(const std::string& itemId) const {
    auto it = items.find(itemId);
    return (it != items.end()) ? it->second : nullptr;
}

void Room::addInspectable(const std::string& target, const std::string& detail) {
    inspectables[target] = detail;
}

void Room::updateInspectable(const std::string& target, const std::string& newDetail) {
    inspectables[target] = newDetail;
}

std::string Room::inspect(const std::string& target) const {
    auto it = inspectables.find(target);
    if (it != inspectables.end()) {
        return it->second;
    }
    return "";
}

void Room::displayRoomInfo() const {
    std::cout << "\n=========================================================\n";
    std::cout << "【" << name << "】\n";
    std::cout << description << "\n\n";

    std::cout << "[可用出口]: ";
    for (const auto& exit : exits) {
        std::cout << exit.first;
        if (isLocked.at(exit.first)) {
            std::cout << "(已锁)";
        }
        std::cout << "  ";
    }
    std::cout << "\n";

    if (!items.empty()) {
        std::cout << "[可见物品]: ";
        for (const auto& pair : items) {
            std::cout << pair.second->getName() << " (" << pair.first << ")  ";
        }
        std::cout << "\n";
    }
    std::cout << "=========================================================\n";
}