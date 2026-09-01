#include "Game.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <functional>
#include <vector>

namespace {
    const int SANITY_CONSUME_PER_MOVE = 1;
    const int TORCH_SANITY_BONUS = 20;
    const int HP_LOSS_IN_DARK = 15;
    const std::string CLOCK_PASSWORD = "4729";
    const std::string ALTAR_PASSWORD = "123";
    const std::string SAVE_FILE = "save.dat";

    int displayWidth(const std::string& s) {
        int width = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            unsigned char c = s[i];
            if ((c & 0x80) == 0) {
                width += 1;
            } else {
                width += 2;
                int len = 0;
                if ((c & 0xE0) == 0xC0) len = 1;
                else if ((c & 0xF0) == 0xE0) len = 2;
                else if ((c & 0xF8) == 0xF0) len = 3;
                i += len;
            }
        }
        return width;
    }

    std::string findItemIdInMap(const std::unordered_map<std::string, std::shared_ptr<Item>>& itemMap, const std::string& input) {
        if (itemMap.count(input)) return input;
        for (const auto& pair : itemMap) {
            if (pair.second->getName() == input) return pair.first;
        }
        return "";
    }

    std::shared_ptr<Item> createItemById(const std::string& id) {
        static const std::unordered_map<std::string, std::function<std::shared_ptr<Item>()>> factory = {
            {"iron_pipe", [](){ return std::make_shared<Item>("iron_pipe", "生锈水管", "一根铁水管。"); }},
            {"matchbox", [](){ return std::make_shared<Item>("matchbox", "火柴盒", "火柴。"); }},
            {"water_flask", [](){ return std::make_shared<Item>("water_flask", "蓄水瓶", "蓄水瓶。"); }},
            {"silver_coin", [](){ return std::make_shared<Item>("silver_coin", "古老银币", "银币。"); }},
            {"acid_flask", [](){ return std::make_shared<Item>("acid_flask", "强酸试剂瓶", "强酸。"); }},
            {"gold_gear", [](){ return std::make_shared<Item>("gold_gear", "黄金齿轮", "齿轮。"); }},
            {"master_key", [](){ return std::make_shared<KeyItem>("master_key", "主钥匙", "主钥匙。", "exit"); }},
            {"holy_water", [](){ return std::make_shared<Item>("holy_water", "纯净圣水", "圣水。"); }},
            {"cloth", [](){ return std::make_shared<Item>("cloth", "破布", "一块干燥的棉织破布。"); }},
            {"wood_stick", [](){ return std::make_shared<Item>("wood_stick", "木枝", "结实的木质枝干。"); }},
            {"sulfur", [](){ return std::make_shared<Item>("sulfur", "硫磺粉末", "黄色结晶粉末，炼金常用材料。"); }},
            {"torch_unlit", [](){ return std::make_shared<Item>("torch_unlit", "简易火把", "结合了破布与木枝，需要火柴点燃。"); }},
            {"note", [](){ return std::make_shared<ClueItem>("note", "研究残页", "羊皮纸描述...", "将排水井取得的水瓶与炼金硫磺混合，可得溶解一切锁链之强酸。"); }}
        };
        auto it = factory.find(id);
        return (it != factory.end()) ? it->second() : nullptr;
    }

    void addInspectableAliases(Room& room, const std::string& detail, std::initializer_list<std::string> aliases) {
        for (const auto& alias : aliases) {
            room.addInspectable(alias, detail);
        }
    }
}

Game::Game() : isRunning(true), isEscaped(false), isPurified(false), waterDrained(false), gearInstalled(false), altarOpened(false) {
    initRecipes();
    initMap();
    player = std::make_unique<Player>("cell", 100, 15);
    visitedRooms.insert("cell");
}

void Game::initRecipes() {
    auto acid = std::make_shared<Item>("acid_flask", "强酸试剂瓶", "具有强剧烈腐蚀性的液体，能腐蚀锁链。");
    craftingRecipes[{"water_flask", "sulfur"}] = acid;
    craftingRecipes[{"sulfur", "water_flask"}] = acid;

    auto torch = std::make_shared<Item>("torch_unlit", "简易火把", "结合了破布与木枝，需要火柴点燃。");
    craftingRecipes[{"cloth", "wood_stick"}] = torch;
    craftingRecipes[{"wood_stick", "cloth"}] = torch;
}

void Game::initMap() {
    auto cell = std::make_shared<Room>("cell", "废弃囚室",
    "石墙冰冷潮湿，四周散发着霉味。北面有一扇用生锈铁条封死的大门，角落有一张破旧【木床】(bed) 和一堆【枯草】(hay)。南面通往【排水井】。");
    addInspectableAliases(*cell, "床板底下掉落着一根坚硬的【生锈水管】(iron_pipe)。", {"木床", "bed"});
    addInspectableAliases(*cell, "枯草堆里藏着盒防潮【火柴盒】(matchbox)。", {"枯草", "hay"});
    cell->addItem(std::make_shared<Item>("iron_pipe", "生锈水管", "一根沉重的铁质水管，可当作杠杆或撬棍使用。"));
    cell->addItem(std::make_shared<Item>("matchbox", "火柴盒", "里面还有几根干燥可用的火柴。"));

    auto well = std::make_shared<Room>("well", "地下排水井",
        "井底积满了刺骨的黑水。墙上固定着一个巨大的【生锈水阀】(valve)。");
    addInspectableAliases(*well, "水阀紧紧卡住了，手劲不够，需要借助某种长条工具 (iron_pipe) 作为杠杆扭动。", {"生锈水阀", "valve"});

    auto corridor = std::make_shared<Room>("corridor", "幽暗长廊",
        "长廊两旁挂着熄灭的壁灯。西边是【炼金工房】，东边是【大图书馆】，北面有一座镶嵌着投币孔的【石雕机关门】(statue)。");
    addInspectableAliases(*corridor, "石雕的嘴巴是一个投币孔，似乎需要投入特定的【银币】(silver_coin) 才能解开通路。", {"石雕机关门", "statue"});

    auto library = std::make_shared<Room>("library", "大图书馆",
        "高耸的书架上摆满了皮革封面的古籍。中央桌上摆着一本【星象古籍】(book) 和残页【羊皮纸】(note)。");
    addInspectableAliases(*library, "书中标记着钟楼齿轮对应代码：4729。并提到圣坛仪式顺序：先左(过去)，再中(现在)，后右(未来)。", {"星象古籍", "book"});
    library->addItem(std::make_shared<ClueItem>("note", "研究残页", "羊皮纸描述：“将排水井取得的水瓶与炼金硫磺混合，可得溶解一切锁链之强酸。”", "将排水井取得的水瓶与炼金硫磺混合，可得溶解一切锁链之强酸。"));
    library->addItem(std::make_shared<Item>("cloth", "破布", "一块干燥的棉织破布。"));
    library->addItem(std::make_shared<Item>("wood_stick", "木枝", "结实的木质枝干。"));

    auto alchemy = std::make_shared<Room>("alchemy", "炼金工房",
        "桌上摆满玻璃试管。角落有一个被厚重铁链缠绕的【铁皮箱】(chest)，地上散落着一袋【硫磺】(sulfur)。");
    addInspectableAliases(*alchemy, "锁链紧固，普通工具无法破开。唯有强酸液 (acid_flask) 能将其融断。", {"铁皮箱", "chest"});
    alchemy->addItem(std::make_shared<Item>("sulfur", "硫磺粉末", "黄色结晶粉末，炼金常用材料。"));

    auto clocktower = std::make_shared<Room>("clocktower", "钟楼机房",
        "巨大的齿轮组停止了转动。主轴上缺了一个【黄金齿轮】(gold_gear)。旁边有个【密码盘】(panel)。");
    addInspectableAliases(*clocktower, "需要先补齐主轴齿轮，再输入 4 位数星象代码 (input 密码)。", {"密码盘", "panel"});

    auto altar = std::make_shared<Room>("altar", "仪式圣坛",
    "散发着诡异红光的圣坛。前排放着三座石质火盆(brazier)：【左火盆】(1)、【中火盆】(2)、【右火盆】(3)。北面是【大门】。");
    addInspectableAliases(*altar, "提示：按照“过去(1) -> 现在(2) -> 未来(3)”的顺序输入代码 (input 123) 点燃三座圣火盆。", {"火盆", "brazier"});

    auto exitRoom = std::make_shared<Room>("exit", "城堡外庭院",
        "月光洒在你的脸上，清凉的夜风吹走了所有的阴霾！你终于逃出了这片 Deep♂Dark♂Fantasy♂！");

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
    std::cout << "=========================================================\n";
    std::cout << "   欢迎来到 MUD 密室逃脱：《Deep♂Dark♂Fantasy♂》\n";
    std::cout << "   输入 'help' 查看完整指令帮助。\n";
    std::cout << "=========================================================\n";

    displayMap();
    rooms[player->getCurrentRoomId()]->displayRoomInfo();

    std::string input;
    while (isRunning && !isEscaped) {
        if (player->getHealth() <= 0) {
            std::cout << "\n[你因体力耗尽倒在了阴暗的地下室中…… GAME OVER]\n";
            break;
        }

        std::cout << "\n> ";
        if (!std::getline(std::cin, input)) break;

        processCommand(input);

        if (isRunning && !isEscaped) {
            std::cout << "\n";
            displayMap();
            rooms[player->getCurrentRoomId()]->displayRoomInfo();
        }
    }
}

void Game::processCommand(const std::string& input) {
    std::stringstream ss(input);
    std::string cmd, arg1, arg2;
    ss >> cmd >> arg1 >> arg2;

    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);

    static const std::unordered_map<std::string, std::function<void()>> commands = {
        {"help", [this](){ std::cout << "\n--- 指令列表 --- \n"
                  << "方向: n/s/e/w 或 north/south/east/west 或 北/南/东/西\n"
                  << "look / l                - 查看当前房间\n"
                  << "inspect <目标>          - 观察环境元素 (支持中文名或英文ID)\n"
                  << "take <物品>             - 拾取物品 (支持中文名或英文ID)\n"
                  << "use <物品>              - 使用物品 (支持中文名或英文ID)\n"
                  << "combine <物品1> <物品2> - 合成物品 (支持中文名或英文ID)\n"
                  << "read <物品>             - 阅读物品 (支持中文名或英文ID)\n"
                  << "input <代码>            - 输入密码\n"
                  << "inv / bag               - 查看背包\n"
                  << "status / st             - 查看状态\n"
                  << "save / load             - 保存/读取\n"
                  << "quit / q                - 退出游戏\n"; }},
        {"h", [this](){ processCommand("help"); }},
        {"look", [this](){ rooms[player->getCurrentRoomId()]->displayRoomInfo(); }},
        {"l", [this](){ processCommand("look"); }},
        {"inv", [this](){ player->showInventory(); }},
        {"bag", [this](){ processCommand("inv"); }},
        {"status", [this](){ player->showStatus(); }},
        {"st", [this](){ processCommand("status"); }},
        {"save", [this](){ saveGame(SAVE_FILE); }},
        {"load", [this](){ loadGame(SAVE_FILE); }},
        {"quit", [this](){ isRunning = false; }},
        {"q", [this](){ processCommand("quit"); }}
    };

    auto cmdIt = commands.find(cmd);
    if (cmdIt != commands.end()) {
        cmdIt->second();
        return;
    }

    if (cmd == "go") { handleGo(arg1); return; }
    if (cmd == "take") { handleTake(arg1); return; }
    if (cmd == "inspect") { handleInspect(arg1); return; }
    if (cmd == "use") { handleUse(arg1); return; }
    if (cmd == "combine" || cmd == "c") { handleCombine(arg1, arg2); return; }
    if (cmd == "read" || cmd == "r") { handleRead(arg1); return; }
    if (cmd == "input" || cmd == "i") { handleInputCode(arg1); return; }

    if (cmd == "n" || cmd == "north" || cmd == "北") { handleGo("north"); return; }
    if (cmd == "s" || cmd == "south" || cmd == "南") { handleGo("south"); return; }
    if (cmd == "e" || cmd == "east" || cmd == "东") { handleGo("east"); return; }
    if (cmd == "w" || cmd == "west" || cmd == "西") { handleGo("west"); return; }

    std::cout << "未知指令，输入 'help' 获取帮助。\n";
}

void Game::handleGo(const std::string& direction) {
    auto currentRoom = rooms[player->getCurrentRoomId()];
    std::string nextRoomId = currentRoom->getExit(direction);

    if (nextRoomId.empty()) {
        std::cout << "那个方向没有通路。\n";
        return;
    }

    if (currentRoom->isExitLocked(direction)) {
        std::string reqKey = currentRoom->getExitKeyId(direction);
        if (!reqKey.empty()) {
            if (player->hasItem(reqKey)) {
                std::cout << "[钥匙] 你使用了 " << player->getItem(reqKey)->getName() << "，成功解锁了前进的道路！\n";
                currentRoom->unlockExit(direction);
                if (reqKey == "silver_coin") {
                    player->removeItem("silver_coin");
                }
            } else {
                auto itemName = createItemById(reqKey);
                std::string hint = (itemName ? itemName->getName() : reqKey);
                std::cout << "[门] 这条通路被封锁了，需要 " << hint << " 才能打开。\n";
                return;
            }
        } else {
            std::cout << "[门] 这条通路被某种机关锁住，需要其他方式开启。\n";
            return;
        }
    }

    player->consumeSanity(SANITY_CONSUME_PER_MOVE);
    if (player->getSanity() <= 0) {
        std::cout << "[警告] 黑暗笼罩了你！你在黑暗中恐慌受创，HP -" << HP_LOSS_IN_DARK << "\n";
        player->modifyHealth(-HP_LOSS_IN_DARK);
    }

    player->setCurrentRoomId(nextRoomId);
    visitedRooms.insert(nextRoomId);

    if (nextRoomId == "exit") {
        isEscaped = true;
        rooms[nextRoomId]->displayRoomInfo();
        if (isPurified) {
            std::cout << "\n[完美结局]\n";
            std::cout << "你成功破除古老圣坛的邪恶诅咒，毫发无损地回到了温暖的阳光之下！\n";
        } else {
            std::cout << "\n[逃脱结局]\n";
            std::cout << "你逃离了地下地下室，但圣坛的阴影诅咒依然附着在你的灵魂深处……\n";
        }
        return;
    }
}

void Game::handleTake(const std::string& itemInput) {
    auto currentRoom = rooms[player->getCurrentRoomId()];
    std::string itemId = findItemIdInMap(currentRoom->getItemsMap(), itemInput);
    if (itemId.empty()) {
        std::cout << "这里没有这个物品: " << itemInput << "\n";
        return;
    }
    auto item = currentRoom->removeItem(itemId);
    if (item) {
        player->addItem(item);
    }
}

void Game::handleInspect(const std::string& target) {
    auto currentRoom = rooms[player->getCurrentRoomId()];
    std::string result = currentRoom->inspect(target);
    if (!result.empty()) {
        std::cout << "\n[观察细节] " << result << "\n";
    } else {
        std::cout << "你仔细看了看 " << target << "，并没有发现什么特别之处。\n";
    }
}

void Game::handleUse(const std::string& itemInput) {
    std::string itemId = findItemIdInMap(player->getInventory(), itemInput);
    if (itemId.empty()) {
        std::cout << "你的背包里没有 " << itemInput << "\n";
        return;
    }

    auto item = player->getItem(itemId);
    std::string currentRoomId = player->getCurrentRoomId();

    if (itemId == "iron_pipe" && currentRoomId == "well" && !waterDrained) {
        waterDrained = true;
        std::cout << "\n[机关] 你将生锈水管插进水阀，用力一扳！黑水迅速退去，井底露出了【蓄水瓶】(water_flask) 和一枚【银币】(silver_coin)！\n";
        rooms["well"]->addItem(std::make_shared<Item>("water_flask", "蓄水瓶", "装满清水的玻璃瓶。"));
        rooms["well"]->addItem(std::make_shared<Item>("silver_coin", "古老银币", "刻有古老纹章的纯银硬币。"));
        addInspectableAliases(*rooms["well"], "水阀已被打开，井底的积水已经排空。", {"生锈水阀", "valve"});
        return;
    }

    if (itemId == "acid_flask" && currentRoomId == "alchemy") {
        std::cout << "\n[酸液] 强酸试剂迅速腐蚀了锁链！铁皮箱打了开来，露出了里面的【黄金齿轮】(gold_gear)！\n";
        rooms["alchemy"]->addItem(std::make_shared<Item>("gold_gear", "黄金齿轮", "雕刻精致的金质齿轮。"));
        addInspectableAliases(*rooms["alchemy"], "铁皮箱已被强酸打开，里面空无一物。", {"铁皮箱", "chest"});
        player->removeItem("acid_flask");
        return;
    }

    if (itemId == "gold_gear" && currentRoomId == "clocktower") {
        gearInstalled = true;
        std::cout << "\n[机关] 黄金齿轮精确卡入主轴！钟楼机房发出轰鸣声，只剩下【密码盘】(panel) 等待对时。\n";
        player->removeItem("gold_gear");
        addInspectableAliases(*rooms["clocktower"], "齿轮已安装，可以输入 4 位数代码 (input 4729)。", {"密码盘", "panel"});
        return;
    }

    if (itemId == "matchbox" && player->hasItem("torch_unlit")) {
        player->removeItem("torch_unlit");
        player->addSanity(TORCH_SANITY_BONUS);
        std::cout << "\n[火] 你点燃了简易火把！周围一片明亮，火把度 (Sanity) 大幅恢复！\n";
        return;
    }

    if (itemId == "holy_water" && currentRoomId == "altar") {
        isPurified = true;
        std::cout << "\n[圣水] 圣水洒向邪恶圣坛，红光瞬间消散，四周笼罩在一片神圣祥和的光辉中！(诅咒已破除)\n";
        player->removeItem("holy_water");
        addInspectableAliases(*rooms["altar"], "圣坛已被净化，三座火盆散发着温暖的金色光芒。", {"火盆", "brazier"});
        return;
    }

    if (item->getType() == ItemType::CONSUMABLE) {
        auto consumable = std::dynamic_pointer_cast<ConsumableItem>(item);
        if (consumable) {
            player->modifyHealth(consumable->getHealthBonus());
            player->addSanity(consumable->getSanityBonus());
            std::cout << "[恢复] 你使用了 " << item->getName() << "，恢复了状态！\n";
            player->removeItem(itemId);
            return;
        }
    }

    // 特殊物品的针对性提示
    if (itemId == "silver_coin") {
        std::cout << "你抛了抛银币，但它似乎应该被投入某个投币口。\n";
        return;
    }
    if (itemId == "matchbox") {
        std::cout << "你划燃了一根火柴，但很快熄灭了，附近没有需要点燃的东西。\n";
        return;
    }
    if (itemId == "acid_flask") {
        std::cout << "强酸试剂瓶非常危险，但这里没有需要腐蚀的锁链。\n";
        return;
    }
    if (itemId == "gold_gear") {
        std::cout << "黄金齿轮应该安装到钟楼的某个位置。\n";
        return;
    }
    if (itemId == "holy_water") {
        std::cout << "圣水似乎只在圣坛处才能发挥净化作用。\n";
        return;
    }

    item->use();
}

void Game::handleCombine(const std::string& input1, const std::string& input2) {
    std::string id1 = findItemIdInMap(player->getInventory(), input1);
    std::string id2 = findItemIdInMap(player->getInventory(), input2);
    if (id1.empty() || id2.empty()) {
        std::cout << "你背包里没有这两种物品，无法进行组合。\n";
        return;
    }

    auto key = std::make_pair(id1, id2);
    auto it = craftingRecipes.find(key);
    if (it != craftingRecipes.end()) {
        player->removeItem(id1);
        player->removeItem(id2);
        player->addItem(it->second);
        std::cout << "[合成] 合成成功！获得了【" << it->second->getName() << "】(" << it->second->getId() << ")！\n";
    } else {
        std::cout << "这两种物品无法组合在一起。\n";
    }
}

void Game::handleRead(const std::string& itemInput) {
    std::string itemId = findItemIdInMap(player->getInventory(), itemInput);
    if (itemId.empty()) {
        std::cout << "你身上没有这个物品。\n";
        return;
    }
    auto item = player->getItem(itemId);
    if (item->getType() == ItemType::CLUE) {
        auto clue = std::dynamic_pointer_cast<ClueItem>(item);
        if (clue) {
            std::cout << "\n[阅读] 文本：\n\"" << clue->getReadText() << "\"\n";
        }
    } else {
        std::cout << "这件物品上没有可阅读的字迹。\n";
    }
}

void Game::handleInputCode(const std::string& code) {
    std::string currentRoomId = player->getCurrentRoomId();

    if (currentRoomId == "clocktower") {
        if (!gearInstalled) {
            std::cout << "齿轮主轴尚未补齐 (缺失 gold_gear)，密码盘无法运转。\n";
            return;
        }
        if (code == CLOCK_PASSWORD) {
            std::cout << "\n咔哒！钟楼指针对齐 4729！北面通往【仪式圣坛】的闸门轰然打开！\n";
            rooms["clocktower"]->unlockExit("north");
            addInspectableAliases(*rooms["clocktower"], "密码已输入正确，通往圣坛的门已开启。", {"密码盘", "panel"});
        } else {
            std::cout << "密码错误，机关无响应。\n";
        }
        return;
    }

    if (currentRoomId == "altar") {
        if (code == ALTAR_PASSWORD) {
            if (!altarOpened) {
                altarOpened = true;
                std::cout << "\n顺次点燃左、中、右三座圣火盆！圣坛底层升起，显露出【主钥匙】(master_key) 与一瓶【纯净圣水】(holy_water)！\n";
                rooms["altar"]->addItem(std::make_shared<KeyItem>("master_key", "主钥匙", "解锁逃生大门的大钥匙。", "exit"));
                rooms["altar"]->addItem(std::make_shared<Item>("holy_water", "纯净圣水", "蕴含神圣力量的清泉，能净化诅咒。"));
                addInspectableAliases(*rooms["altar"], "圣火盆已被正确点燃，圣坛中央升起了放置着钥匙和圣水的石台。", {"火盆", "brazier"});
            } else {
                std::cout << "圣坛已经开启过了。\n";
            }
        } else {
            std::cout << "点燃顺序错误，火盆熄灭了。\n";
        }
        return;
    }

    std::cout << "当前房间没有可以输入密码的机关。\n";
}

void Game::saveGame(const std::string& filename) {
    std::ofstream ofs(filename);
    if (!ofs.is_open()) {
        std::cout << "保存存档失败！\n";
        return;
    }

    ofs << player->getCurrentRoomId() << "\n"
        << player->getHealth() << "\n"
        << player->getSanity() << "\n"
        << isPurified << "\n"
        << waterDrained << "\n"
        << gearInstalled << "\n"
        << altarOpened << "\n";

    ofs << player->getInventory().size() << "\n";
    for (const auto& [id, item] : player->getInventory()) {
        ofs << id << "\n";
    }

    ofs << rooms.size() << "\n";
    for (const auto& [roomId, room] : rooms) {
        ofs << roomId << " " << room->getItemsMap().size() << "\n";
        for (const auto& [itemId, item] : room->getItemsMap()) {
            ofs << itemId << "\n";
        }
    }

    for (const auto& [roomId, room] : rooms) {
        for (const auto& dir : {"north", "south", "east", "west"}) {
            ofs << room->isExitLocked(dir) << " ";
        }
        ofs << "\n";
    }

    ofs << visitedRooms.size() << "\n";
    for (const auto& id : visitedRooms) {
        ofs << id << "\n";
    }

    std::cout << "[保存] 进度已成功保存至 " << filename << "\n";
}

void Game::loadGame(const std::string& filename) {
    std::ifstream ifs(filename);
    if (!ifs.is_open()) {
        std::cout << "未找到存档文件！\n";
        return;
    }

    std::string roomId;
    int hp, san, invCount, roomCount;
    bool purified, drained, gear, altarOpenedState;

    ifs >> roomId >> hp >> san >> purified >> drained >> gear >> altarOpenedState >> invCount;
    if (ifs.fail()) {
        std::cout << "存档文件格式错误！\n";
        return;
    }

    isPurified = purified;
    waterDrained = drained;
    gearInstalled = gear;
    altarOpened = altarOpenedState;

    player->setCurrentRoomId(roomId);
    player->modifyHealth(hp - player->getHealth());
    player->addSanity(san - player->getSanity());

    player->clearInventory();

    for (int i = 0; i < invCount; ++i) {
        std::string itemId;
        ifs >> itemId;
        auto item = createItemById(itemId);
        if (item) {
            player->addItemSilently(item);
        }
    }

    ifs >> roomCount;
    for (int i = 0; i < roomCount; ++i) {
        std::string rid;
        int itemCount;
        ifs >> rid >> itemCount;
        auto roomIt = rooms.find(rid);
        if (roomIt == rooms.end()) continue;
        auto& room = roomIt->second;
        room->clearItems();
        for (int j = 0; j < itemCount; ++j) {
            std::string itemId;
            ifs >> itemId;
            auto item = createItemById(itemId);
            if (item) {
                room->addItemSilently(item);
            }
        }
    }

    for (const auto& [rid, room] : rooms) {
        for (const auto& dir : {"north", "south", "east", "west"}) {
            bool locked;
            ifs >> locked;
            if (room->hasExit(dir)) {
                room->setExitLocked(dir, locked);
            }
        }
    }

    int visitedCount;
    ifs >> visitedCount;
    visitedRooms.clear();
    for (int i = 0; i < visitedCount; ++i) {
        std::string id;
        ifs >> id;
        visitedRooms.insert(id);
    }

    if (waterDrained) {
        addInspectableAliases(*rooms["well"], "水阀已被打开，井底的积水已经排空。", {"生锈水阀", "valve"});
    }
    if (gearInstalled) {
        addInspectableAliases(*rooms["clocktower"], "齿轮已安装，可以输入 4 位数代码 (input 4729)。", {"密码盘", "panel"});
    }
    if (altarOpened) {
        addInspectableAliases(*rooms["altar"], "圣火盆已被正确点燃，圣坛中央升起了放置着钥匙和圣水的石台。", {"火盆", "brazier"});
    }
    if (isPurified) {
        addInspectableAliases(*rooms["altar"], "圣坛已被净化，三座火盆散发着温暖的金色光芒。", {"火盆", "brazier"});
    }

    std::cout << "[读取] 成功读取游戏进度！\n";
    displayMap();
    rooms[player->getCurrentRoomId()]->displayRoomInfo();
}

void Game::displayMap() const {
    std::unordered_map<std::string, std::pair<int,int>> coords = {
        {"exit", {1, 0}},
        {"altar", {1, 1}},
        {"clocktower", {1, 2}},
        {"corridor", {1, 3}},
        {"alchemy", {0, 3}},
        {"library", {2, 3}},
        {"cell", {1, 4}},
        {"well", {1, 5}}
    };

    const int minX = 0, maxX = 2, minY = 0, maxY = 5;
    const int cellWidth = 18;
    const int colWidth = cellWidth + 2;

    std::cout << std::string((maxX - minX + 1) * (colWidth + 1) / 2, ' ') << "N\n";

    std::cout << "+";
    for (int x = minX; x <= maxX; ++x) {
        std::cout << std::string(colWidth, '-') << "+";
    }
    std::cout << "\n";

    for (int y = minY; y <= maxY; ++y) {
        std::cout << "|";
        for (int x = minX; x <= maxX; ++x) {
            std::string roomId;
            for (const auto& [id, coord] : coords) {
                if (coord.first == x && coord.second == y && visitedRooms.count(id)) {
                    roomId = id;
                    break;
                }
            }
            if (!roomId.empty()) {
                std::string display = rooms.at(roomId)->getName();
                if (roomId == player->getCurrentRoomId()) {
                    display = "▶" + display;
                }
                int width = displayWidth(display);
                int leftPad = (colWidth - width) / 2;
                int rightPad = colWidth - width - leftPad;
                std::cout << std::string(leftPad, ' ') << display << std::string(rightPad, ' ') << "|";
            } else {
                std::cout << std::string(colWidth, ' ') << "|";
            }
        }
        std::cout << "\n";
        std::cout << "+";
        for (int x = minX; x <= maxX; ++x) {
            std::cout << std::string(colWidth, '-') << "+";
        }
        std::cout << "\n";
    }

    std::cout << std::string((maxX - minX + 1) * (colWidth + 1) / 2, ' ') << "S\n";
}