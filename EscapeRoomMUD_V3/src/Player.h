// Player.h
#ifndef PLAYER_H
#define PLAYER_H

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

#include "Item.h"

class Player {
private:
    // =========================
    // 玩家位置
    // =========================
    std::string currentRoomId;

    // =========================
    // 玩家状态
    // =========================
    int health;
    int maxHealth;

    int sanity;
    int maxSanity;

    // =========================
    // 玩家背包
    // =========================
    std::unordered_map<
        std::string,
        std::shared_ptr<Item>
    > inventory;

public:
    explicit Player(
        std::string startRoomId,
        int hp = 100,
        int san = 15)
        : currentRoomId(std::move(startRoomId)),
          health(hp > 0 ? hp : 0),
          maxHealth(hp > 0 ? hp : 1),
          sanity(san > 0 ? san : 0),
          maxSanity(30) {}

    ~Player() = default;


    // =========================
    // 房间
    // =========================
    const std::string& getCurrentRoomId() const noexcept {
        return currentRoomId;
    }

    void setCurrentRoomId(
        const std::string& roomId)
    {
        if (!roomId.empty()) {
            currentRoomId = roomId;
        }
    }


    // =========================
    // HP
    // =========================
    int getHealth() const noexcept {
        return health;
    }

    int getMaxHealth() const noexcept {
        return maxHealth;
    }

    void modifyHealth(int delta);


    // =========================
    // Sanity
    // =========================
    int getSanity() const noexcept {
        return sanity;
    }

    int getMaxSanity() const noexcept {
        return maxSanity;
    }

    void consumeSanity(int amount = 1);

    void addSanity(int amount);


    // =========================
    // 背包
    // =========================
    void addItem(
        std::shared_ptr<Item> item);

    void addItemSilently(
        std::shared_ptr<Item> item);

    void clearInventory();

    std::shared_ptr<Item> removeItem(
        const std::string& itemId);

    std::shared_ptr<Item> getItem(
        const std::string& itemId) const;

    bool hasItem(
        const std::string& itemId) const;


    // =========================
    // UI
    // =========================
    void showInventory() const;

    void showStatus() const;


    // =========================
    // 数据访问
    // =========================
    const std::unordered_map<
        std::string,
        std::shared_ptr<Item>
    >& getInventory() const noexcept {
        return inventory;
    }
};

#endif // PLAYER_H