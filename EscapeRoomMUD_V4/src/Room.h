// Room.h
#ifndef ROOM_H
#define ROOM_H

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

#include "Item.h"


class Room {
private:

    using ExitMap =
        std::unordered_map<
            std::string,
            std::string
        >;


    using LockMap =
        std::unordered_map<
            std::string,
            bool
        >;


    using RequiredKeyMap =
        std::unordered_map<
            std::string,
            std::string
        >;


    using ItemMap =
        std::unordered_map<
            std::string,
            std::shared_ptr<Item>
        >;


    using InspectableMap =
        std::unordered_map<
            std::string,
            std::string
        >;


    // ========================================================
    // 基本信息
    // ========================================================

    std::string id;
    std::string name;
    std::string description;


    // ========================================================
    // 出口
    // ========================================================

    ExitMap exits;

    LockMap isLocked;

    RequiredKeyMap requiredKeys;


    // ========================================================
    // 当前物品
    // ========================================================

    ItemMap items;


    // ========================================================
    // 调查对象
    // ========================================================

    InspectableMap inspectables;


public:

    Room(
        std::string roomId,
        std::string roomName,
        std::string roomDescription)
        : id(std::move(roomId)),
          name(std::move(roomName)),
          description(std::move(roomDescription)) {}


    ~Room() = default;


    // ========================================================
    // 基本信息
    // ========================================================

    const std::string& getId()
        const noexcept
    {
        return id;
    }


    const std::string& getName()
        const noexcept
    {
        return name;
    }


    const std::string& getDescription()
        const noexcept
    {
        return description;
    }


    void setDescription(
        const std::string& newDescription)
    {
        description =
            newDescription;
    }


    // ========================================================
    // 出口
    // ========================================================

    void addExit(
        const std::string& direction,
        const std::string& targetId,
        bool locked = false,
        const std::string& keyId = "");


    bool isExitLocked(
        const std::string& direction) const;


    std::string getExitKeyId(
        const std::string& direction) const;


    bool unlockExit(
        const std::string& direction);


    std::string getExit(
        const std::string& direction) const;


    bool hasExit(
        const std::string& direction) const;


    void setExitLocked(
        const std::string& direction,
        bool locked);


    // ========================================================
    // 物品
    // ========================================================

    void addItem(
        std::shared_ptr<Item> item);


    void addItemSilently(
        std::shared_ptr<Item> item);


    void clearItems();


    std::shared_ptr<Item> removeItem(
        const std::string& itemId);


    std::shared_ptr<Item> getItem(
        const std::string& itemId) const;


    const ItemMap& getItemsMap()
        const noexcept
    {
        return items;
    }


    // ========================================================
    // 调查
    // ========================================================

    void addInspectable(
        const std::string& target,
        const std::string& detail);


    void updateInspectable(
        const std::string& target,
        const std::string& newDetail);


    std::string inspect(
        const std::string& target) const;


    // ========================================================
    // 显示
    // ========================================================

    void displayRoomInfo() const;
};

#endif // ROOM_H