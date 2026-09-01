// Game.cpp
#include "Game.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

constexpr int SANITY_CONSUME_PER_MOVE = 1;
constexpr int TORCH_SANITY_BONUS = 20;
constexpr int HP_LOSS_IN_DARK = 15;

const std::string CLOCK_PASSWORD = "4729";
const std::string ALTAR_PASSWORD = "123";
const std::string SAVE_FILE = "save.dat";

const std::vector<std::string> SAVE_ROOM_IDS = {
    "cell",
    "well",
    "corridor",
    "alchemy",
    "library",
    "clocktower",
    "altar",
    "exit"
};

const std::vector<std::string> DIRECTIONS = {
    "north",
    "south",
    "east",
    "west"
};

int displayWidth(const std::string& text) {
    int width = 0;

    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c =
            static_cast<unsigned char>(text[i]);

        if ((c & 0x80U) == 0) {
            ++width;
            continue;
        }

        // UTF-8 常见中文字符按终端占 2 个显示宽度处理。
        ++width;

        int additionalBytes = 0;

        if ((c & 0xE0U) == 0xC0U) {
            additionalBytes = 1;
        } else if ((c & 0xF0U) == 0xE0U) {
            additionalBytes = 2;
        } else if ((c & 0xF8U) == 0xF0U) {
            additionalBytes = 3;
        }

        width += 1;

        if (additionalBytes > 0) {
            const std::size_t skip =
                static_cast<std::size_t>(additionalBytes);

            if (i + skip < text.size()) {
                i += skip;
            }
        }
    }

    return width;
}

std::string findItemIdInMap(
    const std::unordered_map<std::string, std::shared_ptr<Item>>& itemMap,
    const std::string& input)
{
    if (input.empty()) {
        return {};
    }

    // 优先按 ID 查找。
    const auto directIt = itemMap.find(input);
    if (directIt != itemMap.end()) {
        return directIt->first;
    }

    // 再按中文名称查找。
    for (const auto& [id, item] : itemMap) {
        if (item && item->getName() == input) {
            return id;
        }
    }

    return {};
}

std::shared_ptr<Item> createItemById(const std::string& id) {
    using Factory = std::function<std::shared_ptr<Item>()>;

    static const std::unordered_map<std::string, Factory> factory = {
        {
            "iron_pipe",
            [] {
                return std::make_shared<Item>(
                    "iron_pipe",
                    "生锈水管",
                    "一根铁质水管，可作为撬动机关的工具。"
                );
            }
        },
        {
            "matchbox",
            [] {
                return std::make_shared<Item>(
                    "matchbox",
                    "火柴盒",
                    "里面还有几根干燥可用的火柴。"
                );
            }
        },
        {
            "water_flask",
            [] {
                return std::make_shared<Item>(
                    "water_flask",
                    "蓄水瓶",
                    "装满清水的玻璃瓶。"
                );
            }
        },
        {
            "silver_coin",
            [] {
                return std::make_shared<Item>(
                    "silver_coin",
                    "古老银币",
                    "刻有古老纹章的纯银硬币。"
                );
            }
        },
        {
            "acid_flask",
            [] {
                return std::make_shared<Item>(
                    "acid_flask",
                    "强酸试剂瓶",
                    "具有强烈腐蚀性的液体，可以腐蚀锁链。"
                );
            }
        },
        {
            "gold_gear",
            [] {
                return std::make_shared<Item>(
                    "gold_gear",
                    "黄金齿轮",
                    "雕刻精致的金质齿轮。"
                );
            }
        },
        {
            "master_key",
            [] {
                return std::make_shared<KeyItem>(
                    "master_key",
                    "主钥匙",
                    "解锁逃生大门的大钥匙。",
                    "exit"
                );
            }
        },
        {
            "holy_water",
            [] {
                return std::make_shared<Item>(
                    "holy_water",
                    "纯净圣水",
                    "蕴含神圣力量的清泉，能净化诅咒。"
                );
            }
        },
        {
            "cloth",
            [] {
                return std::make_shared<Item>(
                    "cloth",
                    "破布",
                    "一块干燥的棉织破布。"
                );
            }
        },
        {
            "wood_stick",
            [] {
                return std::make_shared<Item>(
                    "wood_stick",
                    "木枝",
                    "结实的木质枝干。"
                );
            }
        },
        {
            "sulfur",
            [] {
                return std::make_shared<Item>(
                    "sulfur",
                    "硫磺粉末",
                    "黄色结晶粉末，炼金常用材料。"
                );
            }
        },
        {
            "torch_unlit",
            [] {
                return std::make_shared<Item>(
                    "torch_unlit",
                    "简易火把",
                    "结合了破布与木枝，需要火柴点燃。"
                );
            }
        },
        {
            "note",
            [] {
                return std::make_shared<ClueItem>(
                    "note",
                    "研究残页",
                    "羊皮纸描述炼金配方。",
                    "将排水井取得的水瓶与炼金硫磺混合，可得溶解一切锁链之强酸。"
                );
            }
        }
    };

    const auto it = factory.find(id);

    if (it == factory.end()) {
        return nullptr;
    }

    return it->second();
}

void addInspectableAliases(
    Room& room,
    const std::string& detail,
    std::initializer_list<std::string> aliases)
{
    for (const auto& alias : aliases) {
        room.addInspectable(alias, detail);
    }
}

bool parseNonNegativeInteger(
    std::istream& input,
    int& value)
{
    long long temp = 0;

    if (!(input >> temp)) {
        return false;
    }

    if (temp < 0 ||
        temp > std::numeric_limits<int>::max()) {
        return false;
    }

    value = static_cast<int>(temp);
    return true;
}

} // namespace


Game::Game()
    : isRunning(true),
      isEscaped(false),
      isPurified(false),
      waterDrained(false),
      gearInstalled(false),
      altarOpened(false)
{
    initRecipes();
    initMap();

    player = std::make_unique<Player>("cell", 100, 15);
    visitedRooms.insert("cell");
}


void Game::initRecipes() {
    auto acid = std::make_shared<Item>(
        "acid_flask",
        "强酸试剂瓶",
        "具有强烈腐蚀性的液体，可以腐蚀锁链。"
    );

    craftingRecipes[{"water_flask", "sulfur"}] = acid;
    craftingRecipes[{"sulfur", "water_flask"}] = acid;

    auto torch = std::make_shared<Item>(
        "torch_unlit",
        "简易火把",
        "结合了破布与木枝，需要火柴点燃。"
    );

    craftingRecipes[{"cloth", "wood_stick"}] = torch;
    craftingRecipes[{"wood_stick", "cloth"}] = torch;
}


void Game::initMap() {
    auto cell = std::make_shared<Room>(
        "cell",
        "废弃囚室",
        "石墙冰冷潮湿，四周散发着霉味。"
        "北面有一扇用生锈铁条封死的大门，"
        "角落有一张破旧【木床】(bed) 和一堆【枯草】(hay)。"
        "南面通往【排水井】。"
    );

    addInspectableAliases(
        *cell,
        "床板底下掉落着一根坚硬的【生锈水管】(iron_pipe)。",
        {"木床", "bed"}
    );

    addInspectableAliases(
        *cell,
        "枯草堆里藏着盒防潮【火柴盒】(matchbox)。",
        {"枯草", "hay"}
    );

    cell->addItem(std::make_shared<Item>(
        "iron_pipe",
        "生锈水管",
        "一根沉重的铁质水管，可作为杠杆或撬棍使用。"
    ));

    cell->addItem(std::make_shared<Item>(
        "matchbox",
        "火柴盒",
        "里面还有几根干燥可用的火柴。"
    ));

    itemInspectableLinks["iron_pipe"] = {
        "木床",
        "bed"
    };

    itemInspectableLinks["matchbox"] = {
        "枯草",
        "hay"
    };


    auto well = std::make_shared<Room>(
        "well",
        "地下排水井",
        "井底积满了刺骨的黑水。"
        "墙上固定着一个巨大的【生锈水阀】(valve)。"
    );

    addInspectableAliases(
        *well,
        "水阀紧紧卡住了，手劲不够，需要借助某种长条工具 "
        "(iron_pipe) 作为杠杆扭动。",
        {"生锈水阀", "valve"}
    );


    auto corridor = std::make_shared<Room>(
        "corridor",
        "幽暗长廊",
        "长廊两旁挂着熄灭的壁灯。"
        "西边是【炼金工房】，东边是【大图书馆】，"
        "北面有一座镶嵌着投币孔的【石雕机关门】(statue)。"
    );

    addInspectableAliases(
        *corridor,
        "石雕的嘴巴是一个投币孔，"
        "似乎需要投入特定的【银币】(silver_coin) 才能解开通路。",
        {"石雕机关门", "statue"}
    );


    auto library = std::make_shared<Room>(
        "library",
        "大图书馆",
        "高耸的书架上摆满了皮革封面的古籍。"
        "中央桌上摆着一本【星象古籍】(book) 和残页【羊皮纸】(note)。"
    );

    addInspectableAliases(
        *library,
        "书中标记着钟楼齿轮对应代码：4729。"
        "并提到圣坛仪式顺序：先左(过去)，再中(现在)，后右(未来)。",
        {"星象古籍", "book"}
    );

    library->addItem(std::make_shared<ClueItem>(
        "note",
        "研究残页",
        "羊皮纸描述炼金配方。",
        "将排水井取得的水瓶与炼金硫磺混合，可得溶解一切锁链之强酸。"
    ));

    library->addItem(std::make_shared<Item>(
        "cloth",
        "破布",
        "一块干燥的棉织破布。"
    ));

    library->addItem(std::make_shared<Item>(
        "wood_stick",
        "木枝",
        "结实的木质枝干。"
    ));


    auto alchemy = std::make_shared<Room>(
        "alchemy",
        "炼金工房",
        "桌上摆满玻璃试管。"
        "角落有一个被厚重铁链缠绕的【铁皮箱】(chest)，"
        "地上散落着一袋【硫磺】(sulfur)。"
    );

    addInspectableAliases(
        *alchemy,
        "锁链紧固，普通工具无法破开。"
        "唯有强酸液 (acid_flask) 能将其融断。",
        {"铁皮箱", "chest"}
    );

    alchemy->addItem(std::make_shared<Item>(
        "sulfur",
        "硫磺粉末",
        "黄色结晶粉末，炼金常用材料。"
    ));


    auto clocktower = std::make_shared<Room>(
        "clocktower",
        "钟楼机房",
        "巨大的齿轮组停止了转动。"
        "主轴上缺了一个【黄金齿轮】(gold_gear)。"
        "旁边有个【密码盘】(panel)。"
    );

    addInspectableAliases(
        *clocktower,
        "需要先补齐主轴齿轮，再输入 4 位数星象代码 (input 密码)。",
        {"密码盘", "panel"}
    );


    auto altar = std::make_shared<Room>(
        "altar",
        "仪式圣坛",
        "散发着诡异红光的圣坛。"
        "前排放着三座石质火盆(brazier)：【左火盆】(1)、"
        "【中火盆】(2)、【右火盆】(3)。北面是【大门】。"
    );

    addInspectableAliases(
        *altar,
        "提示：按照“过去(1) -> 现在(2) -> 未来(3)”的顺序"
        "输入代码 (input 123) 点燃三座圣火盆。",
        {"火盆", "brazier"}
    );


    auto exitRoom = std::make_shared<Room>(
        "exit",
        "城堡外庭院",
        "月光洒在你的脸上，清凉的夜风吹走了所有的阴霾！"
        "你终于逃出了这片 Deep♂Dark♂Fantasy♂！"
    );


    cell->addExit("south", "well");
    well->addExit("north", "cell");

    cell->addExit("north", "corridor", true, "iron_pipe");
    corridor->addExit("south", "cell");

    corridor->addExit("west", "alchemy");
    alchemy->addExit("east", "corridor");

    corridor->addExit("east", "library");
    library->addExit("west", "corridor");

    corridor->addExit("north", "clocktower", true, "silver_coin");
    clocktower->addExit("south", "corridor");

    clocktower->addExit("north", "altar", true, "");
    altar->addExit("south", "clocktower");

    altar->addExit("north", "exit", true, "master_key");


    rooms["cell"] = cell;
    rooms["well"] = well;
    rooms["corridor"] = corridor;
    rooms["library"] = library;
    rooms["alchemy"] = alchemy;
    rooms["clocktower"] = clocktower;
    rooms["altar"] = altar;
    rooms["exit"] = exitRoom;
}


void Game::start() {
    std::cout
        << "=========================================================\n"
        << "   欢迎来到 MUD 密室逃脱：《Deep♂Dark♂Fantasy♂》\n"
        << "   输入 'help' 查看完整指令帮助。\n"
        << "=========================================================\n";

    displayMap();

    auto currentRoomIt = rooms.find(player->getCurrentRoomId());

    if (currentRoomIt != rooms.end()) {
        currentRoomIt->second->displayRoomInfo();
    }

    std::string input;

    while (isRunning && !isEscaped) {
        if (!player || player->getHealth() <= 0) {
            std::cout
                << "\n[你因体力耗尽倒在了阴暗的地下室中…… GAME OVER]\n";
            break;
        }

        std::cout << "\n> ";

        if (!std::getline(std::cin, input)) {
            break;
        }

        processCommand(input);

        if (isRunning && !isEscaped) {
            std::cout << "\n";

            displayMap();

            currentRoomIt = rooms.find(
                player->getCurrentRoomId()
            );

            if (currentRoomIt != rooms.end()) {
                currentRoomIt->second->displayRoomInfo();
            }
        }
    }
}


void Game::processCommand(const std::string& input) {
    std::stringstream ss(input);

    std::string cmd;
    std::string arg1;
    std::string arg2;

    ss >> cmd >> arg1 >> arg2;

    if (cmd.empty()) {
        std::cout << "请输入指令，输入 'help' 查看帮助。\n";
        return;
    }

    // 仅处理 ASCII 指令，避免直接将 char 传给 std::tolower
    // 导致有符号 char 引起未定义行为。
    std::transform(
        cmd.begin(),
        cmd.end(),
        cmd.begin(),
        [](unsigned char c) {
            return static_cast<char>(
                std::tolower(c)
            );
        }
    );


    if (cmd == "help" || cmd == "h") {
        std::cout
            << "\n--- 指令列表 ---\n"
            << "方向: n/s/e/w 或 north/south/east/west 或 北/南/东/西\n"
            << "look / l                - 查看当前房间\n"
            << "inspect <目标>          - 观察环境元素\n"
            << "take <物品>             - 拾取物品\n"
            << "use <物品>              - 使用物品\n"
            << "combine <物品1> <物品2> - 合成物品\n"
            << "read <物品>             - 阅读物品\n"
            << "input <代码>            - 输入密码\n"
            << "inv / bag               - 查看背包\n"
            << "status / st             - 查看状态\n"
            << "save / load             - 保存/读取\n"
            << "quit / q                - 退出游戏\n";
        return;
    }

    if (cmd == "look" || cmd == "l") {
        auto roomIt = rooms.find(player->getCurrentRoomId());

        if (roomIt != rooms.end()) {
            roomIt->second->displayRoomInfo();
        }

        return;
    }

    if (cmd == "inv" || cmd == "bag") {
        player->showInventory();
        return;
    }

    if (cmd == "status" || cmd == "st") {
        player->showStatus();
        return;
    }

    if (cmd == "save") {
        saveGame(SAVE_FILE);
        return;
    }

    if (cmd == "load") {
        loadGame(SAVE_FILE);
        return;
    }

    if (cmd == "quit" || cmd == "q") {
        isRunning = false;
        return;
    }

    if (cmd == "go") {
        if (arg1.empty()) {
            std::cout << "请指定方向，例如：go north。\n";
            return;
        }

        handleGo(arg1);
        return;
    }

    if (cmd == "take") {
        if (arg1.empty()) {
            std::cout << "请指定要拾取的物品。\n";
            return;
        }

        handleTake(arg1);
        return;
    }

    if (cmd == "inspect") {
        if (arg1.empty()) {
            std::cout << "请指定要观察的目标。\n";
            return;
        }

        handleInspect(arg1);
        return;
    }

    if (cmd == "use") {
        if (arg1.empty()) {
            std::cout << "请指定要使用的物品。\n";
            return;
        }

        handleUse(arg1);
        return;
    }

    if (cmd == "combine" || cmd == "c") {
        if (arg1.empty() || arg2.empty()) {
            std::cout
                << "用法：combine <物品1> <物品2>\n";
            return;
        }

        handleCombine(arg1, arg2);
        return;
    }

    if (cmd == "read" || cmd == "r") {
        if (arg1.empty()) {
            std::cout << "请指定要阅读的物品。\n";
            return;
        }

        handleRead(arg1);
        return;
    }

    if (cmd == "input" || cmd == "i") {
        if (arg1.empty()) {
            std::cout << "请输入密码。\n";
            return;
        }

        handleInputCode(arg1);
        return;
    }

    if (cmd == "n" || cmd == "north" || cmd == "北") {
        handleGo("north");
        return;
    }

    if (cmd == "s" || cmd == "south" || cmd == "南") {
        handleGo("south");
        return;
    }

    if (cmd == "e" || cmd == "east" || cmd == "东") {
        handleGo("east");
        return;
    }

    if (cmd == "w" || cmd == "west" || cmd == "西") {
        handleGo("west");
        return;
    }

    std::cout
        << "未知指令，输入 'help' 获取帮助。\n";
}


void Game::handleGo(const std::string& direction) {
    auto currentRoomIt = rooms.find(
        player->getCurrentRoomId()
    );

    if (currentRoomIt == rooms.end()) {
        std::cout
            << "[错误] 当前所在房间不存在，无法移动。\n";
        return;
    }

    const auto& currentRoom = currentRoomIt->second;

    const std::string nextRoomId =
        currentRoom->getExit(direction);

    if (nextRoomId.empty()) {
        std::cout
            << "那个方向没有通路。\n";
        return;
    }

    if (rooms.find(nextRoomId) == rooms.end()) {
        std::cout
            << "[错误] 目标房间不存在，无法移动。\n";
        return;
    }


    if (currentRoom->isExitLocked(direction)) {
        const std::string requiredItem =
            currentRoom->getExitKeyId(direction);

        if (requiredItem.empty()) {
            std::cout
                << "[门] 这条通路被某种机关锁住，需要其他方式开启。\n";
            return;
        }

        if (!player->hasItem(requiredItem)) {
            std::string hint;

            if (requiredItem == "iron_pipe") {
                hint = "需要某种工具撬开铁条";
            } else if (requiredItem == "silver_coin") {
                hint = "需要投入特定的硬币";
            } else if (requiredItem == "master_key") {
                hint = "需要对应的大门钥匙";
            } else {
                hint = "需要特定条件才能打开";
            }

            std::cout
                << "[门] "
                << hint
                << "。\n";

            return;
        }

        auto requiredItemPtr =
            player->getItem(requiredItem);

        if (requiredItemPtr) {
            if (requiredItem == "silver_coin") {
                std::cout
                    << "[钥匙] 你使用了 "
                    << requiredItemPtr->getName()
                    << "，成功解锁了前进的道路！\n";

                player->removeItem(requiredItem);
            } else {
                std::cout
                    << "[工具] 你使用 "
                    << requiredItemPtr->getName()
                    << " 打开了通路。\n";
            }
        }

        currentRoom->unlockExit(direction);
    }


    player->consumeSanity(
        SANITY_CONSUME_PER_MOVE
    );

    if (player->getSanity() <= 0) {
        std::cout
            << "[警告] 黑暗笼罩了你！"
            << "你在黑暗中恐慌受创，HP -"
            << HP_LOSS_IN_DARK
            << "\n";

        player->modifyHealth(
            -HP_LOSS_IN_DARK
        );
    }

    if (player->getHealth() <= 0) {
        std::cout
            << "[GAME OVER] 你失去了继续前进的能力。\n";
        return;
    }


    player->setCurrentRoomId(nextRoomId);
    visitedRooms.insert(nextRoomId);


    if (nextRoomId == "exit") {
        isEscaped = true;

        auto exitIt = rooms.find("exit");

        if (exitIt != rooms.end()) {
            exitIt->second->displayRoomInfo();
        }

        if (isPurified) {
            std::cout
                << "\n[完美结局]\n"
                << "你成功破除古老圣坛的邪恶诅咒，"
                   "毫发无损地回到了温暖的阳光之下！\n";
        } else {
            std::cout
                << "\n[逃脱结局]\n"
                << "你逃离了地下室，但圣坛的阴影诅咒"
                   "依然附着在你的灵魂深处……\n";
        }
    }
}


void Game::handleTake(const std::string& itemInput) {
    auto roomIt = rooms.find(
        player->getCurrentRoomId()
    );

    if (roomIt == rooms.end()) {
        std::cout
            << "[错误] 当前房间不存在。\n";
        return;
    }

    auto& currentRoom = roomIt->second;

    const std::string itemId =
        findItemIdInMap(
            currentRoom->getItemsMap(),
            itemInput
        );

    if (itemId.empty()) {
        std::cout
            << "这里没有这个物品: "
            << itemInput
            << "\n";
        return;
    }

    auto item = currentRoom->removeItem(itemId);

    if (!item) {
        std::cout
            << "[错误] 无法拾取该物品。\n";
        return;
    }

    player->addItem(item);

    updateInspectablesAfterItemTaken(
        itemId,
        currentRoom->getId()
    );
}


void Game::updateInspectablesAfterItemTaken(
    const std::string& itemId,
    const std::string& roomId)
{
    const auto linkIt =
        itemInspectableLinks.find(itemId);

    if (linkIt == itemInspectableLinks.end()) {
        return;
    }

    const auto roomIt = rooms.find(roomId);

    if (roomIt == rooms.end()) {
        return;
    }

    Room& room = *roomIt->second;

    for (const auto& alias : linkIt->second) {
        room.updateInspectable(
            alias,
            "这里空空如也，物品已被拿走。"
        );
    }
}


void Game::handleInspect(const std::string& target) {
    const auto roomIt = rooms.find(
        player->getCurrentRoomId()
    );

    if (roomIt == rooms.end()) {
        std::cout
            << "[错误] 当前房间不存在。\n";
        return;
    }

    const std::string result =
        roomIt->second->inspect(target);

    if (!result.empty()) {
        std::cout
            << "\n[观察细节] "
            << result
            << "\n";
    } else {
        std::cout
            << "这里没有‘"
            << target
            << "’可以观察。\n";
    }
}


void Game::handleUse(const std::string& itemInput) {
    const std::string itemId =
        findItemIdInMap(
            player->getInventory(),
            itemInput
        );

    if (itemId.empty()) {
        std::cout
            << "你的背包里没有 "
            << itemInput
            << "\n";
        return;
    }

    const auto item =
        player->getItem(itemId);

    if (!item) {
        std::cout
            << "[错误] 找不到对应物品。\n";
        return;
    }

    const std::string currentRoomId =
        player->getCurrentRoomId();


    // 生锈水管：排水。
    if (itemId == "iron_pipe" &&
        currentRoomId == "well" &&
        !waterDrained)
    {
        waterDrained = true;

        std::cout
            << "\n[机关] 你将生锈水管插进水阀，用力一扳！"
               "黑水迅速退去，井底露出了"
               "【蓄水瓶】(water_flask) 和一枚"
               "【银币】(silver_coin)！\n";

        auto wellIt = rooms.find("well");

        if (wellIt != rooms.end()) {
            wellIt->second->addItem(
                std::make_shared<Item>(
                    "water_flask",
                    "蓄水瓶",
                    "装满清水的玻璃瓶。"
                )
            );

            wellIt->second->addItem(
                std::make_shared<Item>(
                    "silver_coin",
                    "古老银币",
                    "刻有古老纹章的纯银硬币。"
                )
            );

            addInspectableAliases(
                *wellIt->second,
                "水阀已被打开，井底的积水已经排空。",
                {"生锈水阀", "valve"}
            );
        }

        return;
    }


    // 强酸：打开铁皮箱。
    if (itemId == "acid_flask" &&
        currentRoomId == "alchemy")
    {
        auto alchemyIt = rooms.find("alchemy");

        if (alchemyIt == rooms.end()) {
            std::cout
                << "[错误] 炼金工房不存在。\n";
            return;
        }

        if (!alchemyIt->second->getItem("gold_gear")) {
            std::cout
                << "\n[酸液] 强酸试剂迅速腐蚀了锁链！"
                   "铁皮箱打了开来，露出了里面的"
                   "【黄金齿轮】(gold_gear)！\n";

            alchemyIt->second->addItem(
                std::make_shared<Item>(
                    "gold_gear",
                    "黄金齿轮",
                    "雕刻精致的金质齿轮。"
                )
            );

            addInspectableAliases(
                *alchemyIt->second,
                "铁皮箱已被强酸打开，里面空无一物。",
                {"铁皮箱", "chest"}
            );

            player->removeItem("acid_flask");
        } else {
            std::cout
                << "铁皮箱已经被打开了。\n";
        }

        return;
    }


    // 黄金齿轮：安装到钟楼。
    if (itemId == "gold_gear" &&
        currentRoomId == "clocktower")
    {
        if (gearInstalled) {
            std::cout
                << "黄金齿轮已经安装好了。\n";
            return;
        }

        gearInstalled = true;

        std::cout
            << "\n[机关] 黄金齿轮精确卡入主轴！"
               "钟楼机房发出轰鸣声，只剩下"
               "【密码盘】(panel) 等待对时。\n";

        player->removeItem("gold_gear");

        auto clocktowerIt =
            rooms.find("clocktower");

        if (clocktowerIt != rooms.end()) {
            addInspectableAliases(
                *clocktowerIt->second,
                "齿轮已安装，可以输入 4 位数代码 (input 4729)。",
                {"密码盘", "panel"}
            );
        }

        return;
    }


    // 火柴：点燃简易火把。
    if (itemId == "matchbox" &&
        player->hasItem("torch_unlit"))
    {
        player->removeItem("torch_unlit");
        player->addSanity(TORCH_SANITY_BONUS);

        std::cout
            << "\n[火] 你点燃了简易火把！"
               "周围一片明亮，火把亮度 (Sanity) 大幅恢复！\n";

        return;
    }


    // 圣水：净化圣坛。
    if (itemId == "holy_water" &&
        currentRoomId == "altar")
    {
        if (isPurified) {
            std::cout
                << "圣坛已经被净化过了。\n";
            return;
        }

        isPurified = true;

        std::cout
            << "\n[圣水] 圣水洒向邪恶圣坛，"
               "红光瞬间消散，四周笼罩在一片"
               "神圣祥和的光辉中！(诅咒已破除)\n";

        player->removeItem("holy_water");

        auto altarIt = rooms.find("altar");

        if (altarIt != rooms.end()) {
            addInspectableAliases(
                *altarIt->second,
                "圣坛已被净化，三座火盆散发着温暖的金色光芒。",
                {"火盆", "brazier"}
            );
        }

        return;
    }


    // 通用消耗品逻辑。
    if (item->getType() == ItemType::CONSUMABLE) {
        const auto consumable =
            std::dynamic_pointer_cast<ConsumableItem>(
                item
            );

        if (consumable) {
            player->modifyHealth(
                consumable->getHealthBonus()
            );

            player->addSanity(
                consumable->getSanityBonus()
            );

            std::cout
                << "[恢复] 你使用了 "
                << item->getName()
                << "，恢复了状态！\n";

            player->removeItem(itemId);
            return;
        }
    }


    item->use();
}


void Game::handleCombine(
    const std::string& input1,
    const std::string& input2)
{
    const std::string id1 =
        findItemIdInMap(
            player->getInventory(),
            input1
        );

    const std::string id2 =
        findItemIdInMap(
            player->getInventory(),
            input2
        );

    if (id1.empty() || id2.empty()) {
        std::cout
            << "你背包里没有这两种物品，无法进行组合。\n";
        return;
    }

    // 当前背包是按 ID 存储，一个 ID 只能存在一份。
    // 因此禁止把同一件物品与自身进行组合。
    if (id1 == id2) {
        std::cout
            << "同一件物品不能和自己组合。\n";
        return;
    }

    const auto recipeIt =
        craftingRecipes.find(
            std::make_pair(id1, id2)
        );

    if (recipeIt == craftingRecipes.end()) {
        std::cout
            << "这两种物品无法组合在一起。\n";
        return;
    }

    const auto resultItem =
        recipeIt->second;

    if (!resultItem) {
        std::cout
            << "[错误] 配方结果无效。\n";
        return;
    }

    player->removeItem(id1);
    player->removeItem(id2);
    player->addItem(resultItem);

    std::cout
        << "[合成] 合成成功！获得了【"
        << resultItem->getName()
        << "】("
        << resultItem->getId()
        << ")！\n";
}


void Game::handleRead(const std::string& itemInput) {
    const std::string itemId =
        findItemIdInMap(
            player->getInventory(),
            itemInput
        );

    if (itemId.empty()) {
        std::cout
            << "你身上没有这个物品。\n";
        return;
    }

    const auto item =
        player->getItem(itemId);

    if (!item) {
        std::cout
            << "[错误] 无法读取物品。\n";
        return;
    }

    if (item->getType() != ItemType::CLUE) {
        std::cout
            << "这件物品上没有可阅读的字迹。\n";
        return;
    }

    const auto clue =
        std::dynamic_pointer_cast<ClueItem>(
            item
        );

    if (!clue) {
        std::cout
            << "[错误] 线索物品数据异常。\n";
        return;
    }

    std::cout
        << "\n[阅读] 文本：\n\""
        << clue->getReadText()
        << "\"\n";
}


void Game::handleInputCode(const std::string& code) {
    const std::string currentRoomId =
        player->getCurrentRoomId();


    // 钟楼密码。
    if (currentRoomId == "clocktower") {
        if (!gearInstalled) {
            std::cout
                << "齿轮主轴尚未补齐 "
                   "(缺失 gold_gear)，密码盘无法运转。\n";
            return;
        }

        if (code == CLOCK_PASSWORD) {
            std::cout
                << "\n咔哒！钟楼指针对齐 4729！"
                   "北面通往【仪式圣坛】的闸门轰然打开！\n";

            auto clocktowerIt =
                rooms.find("clocktower");

            if (clocktowerIt != rooms.end()) {
                clocktowerIt->second->unlockExit("north");

                addInspectableAliases(
                    *clocktowerIt->second,
                    "密码已输入正确，通往圣坛的门已开启。",
                    {"密码盘", "panel"}
                );
            }
        } else {
            std::cout
                << "密码错误，机关无响应。\n";
        }

        return;
    }


    // 圣坛密码。
    if (currentRoomId == "altar") {
        if (code != ALTAR_PASSWORD) {
            std::cout
                << "点燃顺序错误，火盆熄灭了。\n";
            return;
        }

        if (altarOpened) {
            std::cout
                << "圣坛已经开启过了。\n";
            return;
        }

        altarOpened = true;

        std::cout
            << "\n顺次点燃左、中、右三座圣火盆！"
               "圣坛底层升起，显露出"
               "【主钥匙】(master_key) 与一瓶"
               "【纯净圣水】(holy_water)！\n";

        auto altarIt = rooms.find("altar");

        if (altarIt != rooms.end()) {
            altarIt->second->addItem(
                std::make_shared<KeyItem>(
                    "master_key",
                    "主钥匙",
                    "解锁逃生大门的大钥匙。",
                    "exit"
                )
            );

            altarIt->second->addItem(
                std::make_shared<Item>(
                    "holy_water",
                    "纯净圣水",
                    "蕴含神圣力量的清泉，能净化诅咒。"
                )
            );

            addInspectableAliases(
                *altarIt->second,
                "圣火盆已被正确点燃，"
                "圣坛中央升起了放置着钥匙和圣水的石台。",
                {"火盆", "brazier"}
            );
        }

        return;
    }


    std::cout
        << "当前房间没有可以输入密码的机关。\n";
}


void Game::saveGame(const std::string& filename) {
    if (!player) {
        std::cout
            << "保存存档失败：玩家数据不存在！\n";
        return;
    }

    std::ofstream ofs(
        filename,
        std::ios::out | std::ios::trunc
    );

    if (!ofs.is_open()) {
        std::cout
            << "保存存档失败！\n";
        return;
    }


    // 玩家基本状态。
    ofs << player->getCurrentRoomId() << '\n'
        << player->getHealth() << '\n'
        << player->getSanity() << '\n'
        << isPurified << '\n'
        << waterDrained << '\n'
        << gearInstalled << '\n'
        << altarOpened << '\n';


    // 背包。
    ofs << player->getInventory().size() << '\n';

    for (const auto& [id, item] :
         player->getInventory())
    {
        if (item) {
            ofs << id << '\n';
        }
    }


    // 房间物品。
    // 使用固定顺序，不依赖 unordered_map 的遍历顺序。
    ofs << SAVE_ROOM_IDS.size() << '\n';

    for (const auto& roomId : SAVE_ROOM_IDS) {
        const auto roomIt =
            rooms.find(roomId);

        if (roomIt == rooms.end()) {
            continue;
        }

        const auto& itemMap =
            roomIt->second->getItemsMap();

        ofs << roomId << ' '
            << itemMap.size()
            << '\n';

        for (const auto& [itemId, item] :
             itemMap)
        {
            if (item) {
                ofs << itemId << '\n';
            }
        }
    }


    // 所有房间的四个方向门锁状态。
    ofs << SAVE_ROOM_IDS.size() << '\n';

    for (const auto& roomId : SAVE_ROOM_IDS) {
        const auto roomIt =
            rooms.find(roomId);

        if (roomIt == rooms.end()) {
            continue;
        }

        ofs << roomId;

        for (const auto& direction : DIRECTIONS) {
            ofs << ' '
                << roomIt->second->isExitLocked(direction);
        }

        ofs << '\n';
    }


    // 已访问房间。
    ofs << visitedRooms.size() << '\n';

    for (const auto& roomId : visitedRooms) {
        ofs << roomId << '\n';
    }


    if (!ofs.good()) {
        std::cout
            << "保存存档时发生写入错误！\n";
        return;
    }

    std::cout
        << "[保存] 进度已成功保存至 "
        << filename
        << "\n";
}


void Game::loadGame(const std::string& filename) {
    if (!player) {
        std::cout
            << "读取存档失败：玩家数据不存在！\n";
        return;
    }

    std::ifstream ifs(filename);

    if (!ifs.is_open()) {
        std::cout
            << "未找到存档文件！\n";
        return;
    }


    std::string roomId;

    int hp = 0;
    int sanity = 0;

    bool purified = false;
    bool drained = false;
    bool gear = false;
    bool altarOpenedState = false;

    int invCount = 0;
    int roomCount = 0;


    // 玩家状态。
    ifs >> roomId
        >> hp
        >> sanity
        >> purified
        >> drained
        >> gear
        >> altarOpenedState;

    if (ifs.fail()) {
        std::cout
            << "存档文件格式错误：玩家状态读取失败！\n";
        return;
    }


    if (rooms.find(roomId) == rooms.end()) {
        std::cout
            << "存档文件格式错误：当前房间不存在！\n";
        return;
    }


    if (!parseNonNegativeInteger(ifs, invCount)) {
        std::cout
            << "存档文件格式错误：背包数量无效！\n";
        return;
    }


    // 先读取背包数据到临时容器，
    // 避免存档损坏时立即破坏当前游戏状态。
    std::vector<std::shared_ptr<Item>> loadedInventory;

    loadedInventory.reserve(
        static_cast<std::size_t>(invCount)
    );

    for (int i = 0; i < invCount; ++i) {
        std::string itemId;

        if (!(ifs >> itemId)) {
            std::cout
                << "存档文件格式错误：背包物品读取失败！\n";
            return;
        }

        auto item = createItemById(itemId);

        if (!item) {
            std::cout
                << "[警告] 存档中的未知物品已忽略："
                << itemId
                << "\n";
            continue;
        }

        loadedInventory.push_back(item);
    }


    // 房间物品。
    if (!parseNonNegativeInteger(ifs, roomCount)) {
        std::cout
            << "存档文件格式错误：房间数量无效！\n";
        return;
    }

    struct LoadedRoomData {
        std::string roomId;
        std::vector<std::shared_ptr<Item>> items;
    };

    std::vector<LoadedRoomData> loadedRooms;

    loadedRooms.reserve(
        static_cast<std::size_t>(roomCount)
    );

    for (int i = 0; i < roomCount; ++i) {
        std::string loadedRoomId;
        int itemCount = 0;

        if (!(ifs >> loadedRoomId) ||
            !parseNonNegativeInteger(ifs, itemCount))
        {
            std::cout
                << "存档文件格式错误：房间数据读取失败！\n";
            return;
        }

        if (rooms.find(loadedRoomId) == rooms.end()) {
            std::cout
                << "[警告] 存档中的未知房间已忽略："
                << loadedRoomId
                << "\n";

            // 仍然读取并跳过该房间的物品。
            for (int j = 0; j < itemCount; ++j) {
                std::string ignoredItem;
                if (!(ifs >> ignoredItem)) {
                    std::cout
                        << "存档文件格式错误：未知房间物品读取失败！\n";
                    return;
                }
            }

            continue;
        }

        LoadedRoomData data;
        data.roomId = loadedRoomId;

        data.items.reserve(
            static_cast<std::size_t>(itemCount)
        );

        for (int j = 0; j < itemCount; ++j) {
            std::string itemId;

            if (!(ifs >> itemId)) {
                std::cout
                    << "存档文件格式错误：房间物品读取失败！\n";
                return;
            }

            auto item = createItemById(itemId);

            if (!item) {
                std::cout
                    << "[警告] 房间中的未知物品已忽略："
                    << itemId
                    << "\n";
                continue;
            }

            data.items.push_back(item);
        }

        loadedRooms.push_back(
            std::move(data)
        );
    }


    // 门锁状态。
    int lockRoomCount = 0;

    if (!parseNonNegativeInteger(
            ifs,
            lockRoomCount))
    {
        std::cout
            << "存档文件格式错误：门锁数据数量无效！\n";
        return;
    }

    struct LoadedLockData {
        std::string roomId;
        std::unordered_map<std::string, bool> locks;
    };

    std::vector<LoadedLockData> loadedLocks;

    loadedLocks.reserve(
        static_cast<std::size_t>(lockRoomCount)
    );

    for (int i = 0; i < lockRoomCount; ++i) {
        std::string loadedRoomId;

        if (!(ifs >> loadedRoomId)) {
            std::cout
                << "存档文件格式错误：门锁房间读取失败！\n";
            return;
        }

        LoadedLockData data;
        data.roomId = loadedRoomId;

        for (const auto& direction : DIRECTIONS) {
            bool locked = false;

            if (!(ifs >> locked)) {
                std::cout
                    << "存档文件格式错误：门锁状态读取失败！\n";
                return;
            }

            data.locks[direction] = locked;
        }

        loadedLocks.push_back(
            std::move(data)
        );
    }


    // 已访问房间。
    int visitedCount = 0;

    if (!parseNonNegativeInteger(
            ifs,
            visitedCount))
    {
        std::cout
            << "存档文件格式错误：访问记录数量无效！\n";
        return;
    }

    std::unordered_set<std::string> loadedVisitedRooms;

    for (int i = 0; i < visitedCount; ++i) {
        std::string visitedRoomId;

        if (!(ifs >> visitedRoomId)) {
            std::cout
                << "存档文件格式错误：访问记录读取失败！\n";
            return;
        }

        if (rooms.find(visitedRoomId) != rooms.end()) {
            loadedVisitedRooms.insert(
                visitedRoomId
            );
        }
    }


    // 到这里说明主要数据已经成功读入，
    // 开始正式覆盖当前游戏状态。
    isPurified = purified;
    waterDrained = drained;
    gearInstalled = gear;
    altarOpened = altarOpenedState;

    isEscaped = false;
    isRunning = true;


    player->setCurrentRoomId(roomId);

    // 直接通过差值恢复数值。
    player->modifyHealth(
        hp - player->getHealth()
    );

    player->addSanity(
        sanity - player->getSanity()
    );


    player->clearInventory();

    for (const auto& item : loadedInventory) {
        player->addItemSilently(item);
    }


    // 清空所有房间当前物品，再按存档恢复。
    for (const auto& roomIdToClear : SAVE_ROOM_IDS) {
        auto roomIt =
            rooms.find(roomIdToClear);

        if (roomIt != rooms.end()) {
            roomIt->second->clearItems();
        }
    }


    for (const auto& roomData : loadedRooms) {
        auto roomIt =
            rooms.find(roomData.roomId);

        if (roomIt == rooms.end()) {
            continue;
        }

        for (const auto& item : roomData.items) {
            roomIt->second->addItemSilently(item);
        }
    }


    // 恢复门锁状态。
    for (const auto& lockData : loadedLocks) {
        auto roomIt =
            rooms.find(lockData.roomId);

        if (roomIt == rooms.end()) {
            continue;
        }

        for (const auto& direction : DIRECTIONS) {
            const auto lockIt =
                lockData.locks.find(direction);

            if (lockIt == lockData.locks.end()) {
                continue;
            }

            roomIt->second->setExitLocked(
                direction,
                lockIt->second
            );
        }
    }


    visitedRooms =
        std::move(loadedVisitedRooms);

    // 当前房间必须被视为已访问。
    visitedRooms.insert(roomId);


    // 恢复动态检查提示。
    auto cellIt = rooms.find("cell");

    if (cellIt != rooms.end()) {
        for (const auto& [itemId, aliases] :
             itemInspectableLinks)
        {
            if (!cellIt->second->getItem(itemId)) {
                for (const auto& alias : aliases) {
                    cellIt->second->updateInspectable(
                        alias,
                        "这里空空如也，物品已被拿走。"
                    );
                }
            } else {
                if (itemId == "iron_pipe") {
                    addInspectableAliases(
                        *cellIt->second,
                        "床板底下掉落着一根坚硬的【生锈水管】(iron_pipe)。",
                        {"木床", "bed"}
                    );
                } else if (itemId == "matchbox") {
                    addInspectableAliases(
                        *cellIt->second,
                        "枯草堆里藏着盒防潮【火柴盒】(matchbox)。",
                        {"枯草", "hay"}
                    );
                }
            }
        }
    }


    if (waterDrained) {
        auto wellIt = rooms.find("well");

        if (wellIt != rooms.end()) {
            addInspectableAliases(
                *wellIt->second,
                "水阀已被打开，井底的积水已经排空。",
                {"生锈水阀", "valve"}
            );
        }
    }


    if (gearInstalled) {
        auto clocktowerIt =
            rooms.find("clocktower");

        if (clocktowerIt != rooms.end()) {
            addInspectableAliases(
                *clocktowerIt->second,
                "齿轮已安装，可以输入 4 位数代码 (input 4729)。",
                {"密码盘", "panel"}
            );
        }
    }


    if (altarOpened) {
        auto altarIt = rooms.find("altar");

        if (altarIt != rooms.end()) {
            addInspectableAliases(
                *altarIt->second,
                "圣火盆已被正确点燃，"
                "圣坛中央升起了放置着钥匙和圣水的石台。",
                {"火盆", "brazier"}
            );
        }
    }


    if (isPurified) {
        auto altarIt = rooms.find("altar");

        if (altarIt != rooms.end()) {
            addInspectableAliases(
                *altarIt->second,
                "圣坛已被净化，"
                "三座火盆散发着温暖的金色光芒。",
                {"火盆", "brazier"}
            );
        }
    }


    // 检查最终状态是否明显不合理。
    if (player->getHealth() <= 0) {
        std::cout
            << "[警告] 读取的存档中玩家 HP 已归零。\n";
    }

    if (player->getSanity() < 0) {
        std::cout
            << "[警告] 存档中的 Sanity 数据异常。\n";
    }


    std::cout
        << "[读取] 成功读取游戏进度！\n";

    displayMap();

    auto currentRoomIt =
        rooms.find(player->getCurrentRoomId());

    if (currentRoomIt != rooms.end()) {
        currentRoomIt->second->displayRoomInfo();
    }
}


void Game::displayMap() const {
    const std::unordered_map<
        std::string,
        std::pair<int, int>
    > coords = {
        {"exit",       {1, 0}},
        {"altar",      {1, 1}},
        {"clocktower", {1, 2}},
        {"corridor",   {1, 3}},
        {"alchemy",    {0, 3}},
        {"library",    {2, 3}},
        {"cell",       {1, 4}},
        {"well",       {1, 5}}
    };


    constexpr int minX = 0;
    constexpr int maxX = 2;
    constexpr int minY = 0;
    constexpr int maxY = 5;

    constexpr int cellWidth = 18;
    constexpr int colWidth = cellWidth + 2;


    std::cout
        << std::string(
            (maxX - minX + 1) *
            (colWidth + 1) / 2,
            ' '
        )
        << "N\n";


    std::cout << "+";

    for (int x = minX; x <= maxX; ++x) {
        std::cout
            << std::string(colWidth, '-')
            << "+";
    }

    std::cout << "\n";


    for (int y = minY; y <= maxY; ++y) {
        std::cout << "|";

        for (int x = minX; x <= maxX; ++x) {
            std::string roomId;

            for (const auto& [id, coordinate] : coords) {
                if (coordinate.first == x &&
                    coordinate.second == y &&
                    visitedRooms.count(id))
                {
                    roomId = id;
                    break;
                }
            }


            if (!roomId.empty()) {
                auto roomIt = rooms.find(roomId);

                if (roomIt == rooms.end()) {
                    std::cout
                        << std::string(
                            colWidth,
                            ' '
                        )
                        << "|";
                    continue;
                }

                std::string display =
                    roomIt->second->getName();

                if (roomId ==
                    player->getCurrentRoomId())
                {
                    display = "▶" + display;
                }


                const int width =
                    displayWidth(display);

                // 防止名称宽度超过地图格子宽度造成负长度。
                if (width >= colWidth) {
                    std::cout
                        << display.substr(
                            0,
                            static_cast<std::size_t>(
                                colWidth
                            )
                        )
                        << "|";
                    continue;
                }


                const int leftPad =
                    (colWidth - width) / 2;

                const int rightPad =
                    colWidth - width - leftPad;


                std::cout
                    << std::string(
                        leftPad,
                        ' '
                    )
                    << display
                    << std::string(
                        rightPad,
                        ' '
                    )
                    << "|";
            } else {
                std::cout
                    << std::string(
                        colWidth,
                        ' '
                    )
                    << "|";
            }
        }

        std::cout << "\n";

        std::cout << "+";

        for (int x = minX; x <= maxX; ++x) {
            std::cout
                << std::string(
                    colWidth,
                    '-'
                )
                << "+";
        }

        std::cout << "\n";
    }


    std::cout
        << std::string(
            (maxX - minX + 1) *
            (colWidth + 1) / 2,
            ' '
        )
        << "S\n";
}


void Game::clearScreen() const {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}