// Room.cpp

#include "Room.h"

#include <iostream>
#include <utility>


// ============================================================
// 出口
// ============================================================

void Room::addExit(
    const std::string& direction,
    const std::string& targetId,
    bool locked,
    const std::string& keyId)
{
    if (direction.empty() ||
        targetId.empty())
    {
        return;
    }


    exits[direction] = targetId;

    isLocked[direction] = locked;


    if (locked) {
        requiredKeys[direction] = keyId;
    }
    else {
        requiredKeys.erase(direction);
    }
}


bool Room::isExitLocked(
    const std::string& direction) const
{
    const auto it =
        isLocked.find(direction);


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
    if (!hasExit(direction)) {
        return false;
    }


    const auto lockIt =
        isLocked.find(direction);


    if (lockIt == isLocked.end()) {
        return false;
    }


    lockIt->second = false;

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
    return exits.find(direction)
        != exits.end();
}


void Room::setExitLocked(
    const std::string& direction,
    bool locked)
{
    if (!hasExit(direction)) {
        return;
    }


    isLocked[direction] =
        locked;


    if (!locked) {
        requiredKeys.erase(direction);
    }
}


// ============================================================
// 物品
// ============================================================

void Room::addItem(
    std::shared_ptr<Item> item)
{
    if (!item) {
        return;
    }


    items[item->getId()] =
        std::move(item);
}


void Room::addItemSilently(
    std::shared_ptr<Item> item)
{
    if (!item) {
        return;
    }


    items[item->getId()] =
        std::move(item);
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


    auto item =
        std::move(it->second);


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


// ============================================================
// inspect
// ============================================================

void Room::addInspectable(
    const std::string& target,
    const std::string& detail)
{
    if (target.empty()) {
        return;
    }


    inspectables[target] =
        detail;
}


void Room::updateInspectable(
    const std::string& target,
    const std::string& newDetail)
{
    if (target.empty()) {
        return;
    }


    inspectables[target] =
        newDetail;
}


std::string Room::inspect(
    const std::string& target) const
{
    // --------------------------------------------------------
    // 优先寻找环境调查对象。
    // --------------------------------------------------------

    const auto inspectIt =
        inspectables.find(target);


    if (inspectIt !=
        inspectables.end())
    {
        return inspectIt->second;
    }


    // --------------------------------------------------------
    // 再寻找当前仍存在的物品。
    //
    // 因此：
    // take note
    // 后
    // inspect note
    // 就自然失效。
    // --------------------------------------------------------

    const auto directItem =
        items.find(target);


    if (directItem !=
        items.end() &&
        directItem->second)
    {
        return directItem->second
            ->getDescription();
    }


    for (const auto& [
             id,
             item
         ] : items)
    {
        if (item &&
            item->getName() == target)
        {
            return item->getDescription();
        }
    }


    return {};
}


// ============================================================
// 房间显示
// ============================================================

void Room::displayRoomInfo() const {

    std::cout
        << "\n=========================================================\n"
        << "【"
        << name
        << "】\n"
        << description
        << "\n\n";


    // --------------------------------------------------------
    // 出口
    // --------------------------------------------------------

    std::cout
        << "[出口]: ";


    if (exits.empty()) {
        std::cout
            << "(无)";
    }
    else {

        for (const auto& [
                 direction,
                 target
             ] : exits)
        {
            std::cout
                << direction;


            const auto lockIt =
                isLocked.find(
                    direction
                );


            if (lockIt !=
                isLocked.end() &&
                lockIt->second)
            {
                std::cout
                    << "(已锁)";
            }


            std::cout
                << "  ";
        }
    }


    std::cout
        << "\n";


    // --------------------------------------------------------
    // 当前实际存在的物品
    //
    // 这是解决“描述与实际状态不同步”的关键。
    // --------------------------------------------------------

    if (!items.empty()) {

        std::cout
            << "[可见物品]: ";


        bool first = true;


        for (const auto& [
                 id,
                 item
             ] : items)
        {
            if (!item) {
                continue;
            }


            if (!first) {
                std::cout
                    << "  ";
            }


            std::cout
                << item->getName()
                << " ("
                << id
                << ")";


            first = false;
        }


        std::cout
            << "\n";
    }


    std::cout
        << "=========================================================\n";
}