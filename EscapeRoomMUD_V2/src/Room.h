#ifndef ROOM_H
#define ROOM_H

#include <string>
#include <unordered_map>
#include <memory>
#include "Item.h"

class Room {
private:
    std::string id;
    std::string name;
    std::string description;

    std::unordered_map<std::string, std::string> exits;
    std::unordered_map<std::string, bool> isLocked;
    std::unordered_map<std::string, std::string> requiredKeys;

    std::unordered_map<std::string, std::shared_ptr<Item>> items;
    std::unordered_map<std::string, std::string> inspectables;

public:
    Room(std::string id, std::string name, std::string description)
        : id(std::move(id)), name(std::move(name)), description(std::move(description)) {}

    std::string getId() const { return id; }
    std::string getName() const { return name; }
    std::string getDescription() const { return description; }
    void setDescription(const std::string& newDesc) { description = newDesc; }

    void addExit(const std::string& dir, const std::string& targetId, bool locked = false, const std::string& keyId = "");
    bool isExitLocked(const std::string& dir) const;
    std::string getExitKeyId(const std::string& dir) const;
    bool unlockExit(const std::string& dir);
    std::string getExit(const std::string& dir) const;
    bool hasExit(const std::string& dir) const;
    void setExitLocked(const std::string& dir, bool locked);

    void addItem(std::shared_ptr<Item> item);
    void addItemSilently(std::shared_ptr<Item> item);
    void clearItems();
    std::shared_ptr<Item> removeItem(const std::string& itemId);
    std::shared_ptr<Item> getItem(const std::string& itemId) const;

    void addInspectable(const std::string& target, const std::string& detail);
    void updateInspectable(const std::string& target, const std::string& newDetail);
    std::string inspect(const std::string& target) const;

    void displayRoomInfo() const;
    const std::unordered_map<std::string, std::shared_ptr<Item>>& getItemsMap() const { return items; }
};

#endif // ROOM_H