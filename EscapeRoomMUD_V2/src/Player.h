#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <unordered_map>
#include <memory>
#include "Item.h"

class Player {
private:
    std::string currentRoomId;
    int health;
    int maxHealth;
    int sanity;
    int maxSanity;
    std::unordered_map<std::string, std::shared_ptr<Item>> inventory;

public:
    Player(std::string startRoomId, int hp = 100, int san = 15)
        : currentRoomId(std::move(startRoomId)), health(hp), maxHealth(hp), sanity(san), maxSanity(30) {}

    std::string getCurrentRoomId() const { return currentRoomId; }
    void setCurrentRoomId(const std::string& roomId) { currentRoomId = roomId; }

    int getHealth() const { return health; }
    void modifyHealth(int delta);

    int getSanity() const { return sanity; }
    void consumeSanity(int amount = 1);
    void addSanity(int amount);

    void addItem(std::shared_ptr<Item> item);
    void addItemSilently(std::shared_ptr<Item> item);
    void clearInventory();
    std::shared_ptr<Item> removeItem(const std::string& itemId);
    std::shared_ptr<Item> getItem(const std::string& itemId) const;
    bool hasItem(const std::string& itemId) const;

    void showInventory() const;
    void showStatus() const;

    const std::unordered_map<std::string, std::shared_ptr<Item>>& getInventory() const { return inventory; }
};

#endif // PLAYER_H