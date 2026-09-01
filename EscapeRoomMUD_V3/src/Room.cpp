// Room.cpp

#include "Room.h"

#include <iostream>
#include <utility>


void Room::addExit(
    const std::string& direction,
    const std::string& targetId,
    bool locked,
    const std::string& keyId)
{
    if (direction.empty() || targetId.empty()) {
        return;
    }

    exits[direction] = targetId;
    isLocked[direction] = locked;

    if (locked) {
        requiredKeys[direction] = keyId;
    } else {
        // 防止重复添加同名出口时残留旧的钥匙要求。
        requiredKeys.erase(direction);
    }
}


bool Room::isExitLocked(
    const std::string& direction) const
{
    const auto it = isLocked.find(direction);

    if (it == isLocked.end()) {
        return false;
    }

    return it->second;
}


std::string Room::getExitKeyId(
    const std::string& direction) const
{
    const auto it =
        requiredKeys.find(direction);

    if (it == requiredKeys.end()) {
        return {};
    }

    return it->second;
}


bool Room::unlockExit(
    const std::string& direction)
{
    const auto exitIt =
        exits.find(direction);

    if (exitIt == exits.end()) {
        return false;
    }

    const auto lockIt =
        isLocked.find(direction);

    if (lockIt == isLocked.end()) {
        return false;
    }

    lockIt->second = false;

    // 门已经打开，不再需要记录钥匙。
    requiredKeys.erase(direction);

    return true;
}


std::string Room::getExit(
    const std::string& direction) const
{
    const auto it =
        exits.find(direction);

    if (it == exits.end()) {
        return {};
    }

    return it->second;
}


bool Room::hasExit(
    const std::string& direction) const
{
    return exits.find(direction) != exits.end();
}


void Room::setExitLocked(
    const std::string& direction,
    bool locked)
{
    // 不允许给不存在的出口设置状态。
    if (!hasExit(direction)) {
        return;
    }

    isLocked[direction] = locked;

    if (!locked) {
        requiredKeys.erase(direction);
    }
}


void Room::addItem(
    std::shared_ptr<Item> item)
{
    if (!item) {
        return;
    }

    items[item->getId()] = std::move(item);
}


void Room::addItemSilently(
    std::shared_ptr<Item> item)
{
    if (!item) {
        return;
    }

    items[item->getId()] = std::move(item);
}


void Room::clearItems() {
    items.clear();
}


std::shared_ptr<Item> Room::removeItem(
    const std::string& itemId)
{
    const auto it =
        items.find(itemId);

    if (it == items.end()) {
        return nullptr;
    }

    auto item = std::move(it->second);

    items.erase(it);

    return item;
}


std::shared_ptr<Item> Room::getItem(
    const std::string& itemId) const
{
    const auto it =
        items.find(itemId);

    if (it == items.end()) {
        return nullptr;
    }

    return it->second;
}


void Room::addInspectable(
    const std::string& target,
    const std::string& detail)
{
    if (target.empty()) {
        return;
    }

    inspectables[target] = detail;
}


void Room::updateInspectable(
    const std::string& target,
    const std::string& newDetail)
{
    if (target.empty()) {
        return;
    }

    inspectables[target] = newDetail;
}


std::string Room::inspect(
    const std::string& target) const
{
    const auto it =
        inspectables.find(target);

    if (it == inspectables.end()) {
        return {};
    }

    return it->second;
}


void Room::displayRoomInfo() const {
    std::cout
        << "\n=========================================================\n"
        << "【" << name << "】\n"
        << description
        << "\n\n";


    std::cout << "[可用出口]: ";

    if (exits.empty()) {
        std::cout << "(无)";
    } else {
        for (const auto& [direction, target] : exits) {
            std::cout << direction;

            const auto lockIt =
                isLocked.find(direction);

            if (lockIt != isLocked.end() &&
                lockIt->second)
            {
                std::cout << "(已锁)";
            }

            std::cout << "  ";
        }
    }

    std::cout << "\n";


    if (!items.empty()) {
        std::cout << "[可见物品]: ";

        for (const auto& [id, item] : items) {
            if (!item) {
                continue;
            }

            std::cout
                << item->getName()
                << " ("
                << id
                << ")  ";
        }

        std::cout << "\n";
    }


    std::cout
        << "=========================================================\n";
}