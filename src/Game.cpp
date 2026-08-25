#include "Game.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>

Game::Game() : isRunning(true), isEscaped(false), isPurified(false), waterDrained(false), gearInstalled(false) {
    initRecipes();
    initMap();
    player = std::make_unique<Player>("cell", 100, 15);
}

void Game::initRecipes() {
    // 1. 空玻璃瓶 (water_flask) + 硫磺 (sulfur) -> 强酸试剂瓶 (acid_flask)
    auto acid = std::make_shared<Item>("acid_flask", "强酸试剂瓶", "具有强剧烈腐蚀性的液体，能腐蚀锁链。");
    craftingRecipes[{"water_flask", "sulfur"}] = acid;
    craftingRecipes[{"sulfur", "water_flask"}] = acid;

    // 2. 破布 (cloth) + 木枝 (wood_stick) -> 未点燃火把 (torch_unlit)
    auto torch = std::make_shared<Item>("torch_unlit", "简易火把", "结合了破布与木枝，需要火柴点燃。");
    craftingRecipes[{"cloth", "wood_stick"}] = torch;
    craftingRecipes[{"wood_stick", "cloth"}] = torch;
}

void Game::initMap() {
    // --- Zone 1: 牢狱区 ---
    auto cell = std::make_shared<Room>("cell", "废弃囚室",
        "石墙冰冷潮湿，四周散发着霉味。北面有一扇用生锈铁条封死的大门，角落有一张破旧【木床】和一堆【枯草】。南面通往【排水井】。");
    cell->addInspectable("木床", "床板底下掉落着一根坚硬的【生锈水管】(iron_pipe)。");
    cell->addInspectable("枯草", "枯草堆里藏着盒防潮【火柴盒】(matchbox)。");
    cell->addItem(std::make_shared<Item>("iron_pipe", "生锈水管", "一根沉重的铁质水管，可当作杠杆或撬棍使用。"));
    cell->addItem(std::make_shared<Item>("matchbox", "火柴盒", "里面还有几根干燥可用的火柴。"));

    auto well = std::make_shared<Room>("well", "地下排水井",
        "井底积满了刺骨的黑水。墙上固定着一个巨大的【生锈水阀】(valve)。");
    well->addInspectable("水阀", "水阀紧紧卡住了，手劲不够，需要借助某种长条工具 (iron_pipe) 作为杠杆扭动。");

    // --- Zone 2: 炼金与档案区 ---
    auto corridor = std::make_shared<Room>("corridor", "幽暗长廊",
        "长廊两旁挂着熄灭的壁灯。西边是【炼金工房】，东边是【大图书馆】，北面有一座镶嵌着投币孔的【石雕机关门】(statue)。");
    corridor->addInspectable("石雕机关门", "石雕的嘴巴是一个投币孔，似乎需要投入特定的【银币】(silver_coin) 才能解开通路。");

    auto library = std::make_shared<Room>("library", "大图书馆",
        "高耸的书架上摆满了皮革封面的古籍。中央桌上摆着一本【星象古籍】(book) 和残页【羊皮纸】(note)。");
    library->addInspectable("星象古籍", "书中标记着钟楼齿轮对应代码：4729。并提到圣坛仪式顺序：先左(过去)，再中(现在)，后右(未来)。");
    library->addItem(std::make_shared<ClueItem>("note", "研究残页", "羊皮纸描述：“将排水井取得的水瓶与炼金硫磺混合，可得溶解一切锁链之强酸。”", "将排水井取得的水瓶与炼金硫磺混合，可得溶解一切锁链之强酸。"));
    library->addItem(std::make_shared<Item>("cloth", "破布", "一块干燥的棉织破布。"));
    library->addItem(std::make_shared<Item>("wood_stick", "木枝", "结实的木质枝干。"));

    auto alchemy = std::make_shared<Room>("alchemy", "炼金工房",
        "桌上摆满玻璃试管。角落有一个被厚重铁链缠绕的【铁皮箱】(chest)，地上散落着一袋【硫磺】(sulfur)。");
    alchemy->addInspectable("铁皮箱", "锁链紧固，普通工具无法破开。唯有强酸液 (acid_flask) 能将其融断。");
    alchemy->addItem(std::make_shared<Item>("sulfur", "硫磺粉末", "黄色结晶粉末，炼金常用材料。"));

    // --- Zone 3: 钟楼与圣坛区 ---
    auto clocktower = std::make_shared<Room>("clocktower", "钟楼机房",
        "巨大的齿轮组停止了转动。主轴上缺了一个【黄金齿轮】(gold_gear)。旁边有个【密码盘】(panel)。");
    clocktower->addInspectable("密码盘", "需要先补齐主轴齿轮，再输入 4 位数星象代码 (input 密码)。");

    auto altar = std::make_shared<Room>("altar", "仪式圣坛",
        "散发着诡异红光的圣坛。前排放着三座石质火盆：【左火盆】(1)、【中火盆】(2)、【右火盆】(3)。北面是【大门】。");
    altar->addInspectable("火盆", "提示：按照“过去(1) -> 现在(2) -> 未来(3)”的顺序输入代码 (input 123) 点燃三座圣火盆。");

    auto exitRoom = std::make_shared<Room>("exit", "城堡外庭院",
        "月光洒在你的脸上，清凉的夜风吹走了所有的阴霾！你终于逃出了这片 Deep♂Dark♂Fantasy♂！");

    // 出口与锁链连接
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

    clocktower->addExit("north", "altar", true, "clock_unlocked");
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

    rooms[player->getCurrentRoomId()]->displayRoomInfo();

    std::string input;
    while (isRunning && !isEscaped) {
        if (player->getHealth() <= 0) {
            std::cout << "\n💀 【你因体力耗尽倒在了阴暗的地下室中…… GAME OVER】\n";
            break;
        }

        std::cout << "\n> ";
        if (!std::getline(std::cin, input)) break;

        processCommand(input);
    }
}

void Game::processCommand(const std::string& input) {
    std::stringstream ss(input);
    std::string cmd, arg1, arg2;
    ss >> cmd >> arg1 >> arg2;

    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);

    if (cmd == "help") {
        std::cout << "\n--- 📖 指令列表 --- \n"
                  << "go <方向>               - 向 north/south/east/west 移动\n"
                  << "look / l                - 重新查看当前房间信息\n"
                  << "inspect <目标>          - 仔细观察环境元素 (如 inspect 木床)\n"
                  << "take <物品ID>           - 拾取场景中的物品\n"
                  << "use <物品ID>            - 使用背包中的物品\n"
                  << "combine <物品1> <物品2> - 将背包中的两种物品进行合成\n"
                  << "read <物品ID>           - 阅读书信/残页内容\n"
                  << "input <代码/密码>       - 触发机关/输入密码 (如 input 4729)\n"
                  << "inv                     - 查看背包\n"
                  << "status                  - 查看角色生命值与火把状态\n"
                  << "save / load             - 保存/读取游戏进度\n"
                  << "quit                    - 退出游戏\n";
        return;
    }

    if (cmd == "look" || cmd == "l") { rooms[player->getCurrentRoomId()]->displayRoomInfo(); return; }
    if (cmd == "inv") { player->showInventory(); return; }
    if (cmd == "status") { player->showStatus(); return; }
    if (cmd == "go") { handleGo(arg1); return; }
    if (cmd == "take") { handleTake(arg1); return; }
    if (cmd == "inspect") { handleInspect(arg1); return; }
    if (cmd == "use") { handleUse(arg1); return; }
    if (cmd == "combine") { handleCombine(arg1, arg2); return; }
    if (cmd == "read") { handleRead(arg1); return; }
    if (cmd == "input") { handleInputCode(arg1); return; }
    if (cmd == "save") { saveGame("save.dat"); return; }
    if (cmd == "load") { loadGame("save.dat"); return; }
    if (cmd == "quit") { isRunning = false; return; }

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
        if (player->hasItem(reqKey)) {
            std::cout << "🔑 你使用了 " << player->getItem(reqKey)->getName() << "，成功解锁了前进的道路！\n";
            currentRoom->unlockExit(direction);
        } else {
            std::cout << "🚪 这条通路被封锁了，需要特定物品或机关解开 (提示需要: " << reqKey << ")。\n";
            return;
        }
    }

    // 火把消耗逻辑
    player->consumeSanity(1);
    if (player->getSanity() <= 0) {
        std::cout << "⚠️ 【黑暗笼罩了你！你在黑暗中恐慌受创，HP -15】\n";
        player->modifyHealth(-15);
    }

    player->setCurrentRoomId(nextRoomId);

    if (nextRoomId == "exit") {
        isEscaped = true;
        rooms[nextRoomId]->displayRoomInfo();
        if (isPurified) {
            std::cout << "\n✨ 🌟 【TRUE END - 完美解脱】 🌟 ✨\n";
            std::cout << "你成功破除古老圣坛的邪恶诅咒，毫发无损地回到了温暖的阳光之下！\n";
        } else {
            std::cout << "\n🏃 【NORMAL END - 带伤逃脱】\n";
            std::cout << "你逃离了地下地下室，但圣坛的阴影诅咒依然附着在你的灵魂深处……\n";
        }
        return;
    }

    rooms[nextRoomId]->displayRoomInfo();
}

void Game::handleTake(const std::string& itemId) {
    auto currentRoom = rooms[player->getCurrentRoomId()];
    auto item = currentRoom->removeItem(itemId);

    if (item) {
        player->addItem(item);
    } else {
        std::cout << "这里没有这个物品: " << itemId << "\n";
    }
}

void Game::handleInspect(const std::string& target) {
    auto currentRoom = rooms[player->getCurrentRoomId()];
    std::string result = currentRoom->inspect(target);

    if (!result.empty()) {
        std::cout << "\n🔍 【观察细节】 " << result << "\n";
    } else {
        std::cout << "你仔细看了看 " << target << "，并没有发现什么特别之处。\n";
    }
}

void Game::handleUse(const std::string& itemId) {
    auto item = player->getItem(itemId);
    if (!item) {
        std::cout << "你的背包里没有 " << itemId << "\n";
        return;
    }

    std::string currentRoomId = player->getCurrentRoomId();

    // 特殊环境物品互动使用
    if (itemId == "iron_pipe" && currentRoomId == "well" && !waterDrained) {
        waterDrained = true;
        std::cout << "\n⚙️ 你将生锈水管插进水阀，用力一扳！黑水迅速退去，井底露出了【蓄水瓶】(water_flask) 和一枚【银币】(silver_coin)！\n";
        rooms["well"]->addItem(std::make_shared<Item>("water_flask", "蓄水瓶", "装满清水的玻璃瓶。"));
        rooms["well"]->addItem(std::make_shared<Item>("silver_coin", "古老银币", "刻有古老纹章的纯银硬币。"));
        rooms["well"]->updateInspectable("水阀", "水阀已被打开，井底的积水已经排空。");
        return;
    }

    if (itemId == "acid_flask" && currentRoomId == "alchemy") {
        std::cout << "\n🧪 强酸试剂迅速腐蚀了锁链！铁皮箱打了开来，露出了里面的【黄金齿轮】(gold_gear)！\n";
        rooms["alchemy"]->addItem(std::make_shared<Item>("gold_gear", "黄金齿轮", "雕刻精致的金质齿轮。"));
        player->removeItem("acid_flask");
        return;
    }

    if (itemId == "gold_gear" && currentRoomId == "clocktower") {
        gearInstalled = true;
        std::cout << "\n⚙️ 黄金齿轮精确卡入主轴！钟楼机房发出轰鸣声，只剩下【密码盘】(panel) 等待对时。\n";
        player->removeItem("gold_gear");
        return;
    }

    if (itemId == "matchbox" && player->hasItem("torch_unlit")) {
        player->removeItem("torch_unlit");
        player->addSanity(20);
        std::cout << "\n🔥 你点燃了简易火把！周围一片明亮，火把度 (Sanity) 大幅恢复！\n";
        return;
    }

    if (itemId == "holy_water" && currentRoomId == "altar") {
        isPurified = true;
        std::cout << "\n💧 圣水洒向邪恶圣坛，红光瞬间消散，四周笼罩在一片神圣祥和的光辉中！(诅咒已破除)\n";
        player->removeItem("holy_water");
        return;
    }

    if (item->getType() == ItemType::CONSUMABLE) {
        auto consumable = std::dynamic_pointer_cast<ConsumableItem>(item);
        if (consumable) {
            player->modifyHealth(consumable->getHealthBonus());
            player->addSanity(consumable->getSanityBonus());
            std::cout << "❤️ 你使用了 " << item->getName() << "，恢复了状态！\n";
            player->removeItem(itemId);
            return;
        }
    }

    item->use();
}

void Game::handleCombine(const std::string& item1Id, const std::string& item2Id) {
    if (!player->hasItem(item1Id) || !player->hasItem(item2Id)) {
        std::cout << "你背包里没有这两个物品，无法进行组合。\n";
        return;
    }

    auto key = std::make_pair(item1Id, item2Id);
    auto it = craftingRecipes.find(key);

    if (it != craftingRecipes.end()) {
        player->removeItem(item1Id);
        player->removeItem(item2Id);
        player->addItem(it->second);
        std::cout << "🛠️ 合成成功！获得了【" << it->second->getName() << "】(" << it->second->getId() << ")！\n";
    } else {
        std::cout << "这两种物品无法组合在一起。\n";
    }
}

void Game::handleRead(const std::string& itemId) {
    auto item = player->getItem(itemId);
    if (!item) {
        std::cout << "你身上没有这个物品。\n";
        return;
    }

    if (item->getType() == ItemType::CLUE) {
        auto clue = std::dynamic_pointer_cast<ClueItem>(item);
        if (clue) {
            std::cout << "\n📜 【研读文本】:\n\"" << clue->getReadText() << "\"\n";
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
        if (code == "4729") {
            std::cout << "\n咔哒！钟楼指针对齐 4729！北面通往【仪式圣坛】的闸门轰然打开！\n";
            rooms["clocktower"]->unlockExit("north");
        } else {
            std::cout << "密码错误，机关无响应。\n";
        }
        return;
    }

    if (currentRoomId == "altar") {
        if (code == "123") {
            std::cout << "\n🔥🔥🔥 顺次点燃左、中、右三座圣火盆！圣坛底层升起，显露出【主钥匙】(master_key) 与一瓶【纯净圣水】(holy_water)！\n";
            rooms["altar"]->addItem(std::make_shared<KeyItem>("master_key", "主钥匙", "解锁逃生大门的大钥匙。", "exit"));
            rooms["altar"]->addItem(std::make_shared<Item>("holy_water", "纯净圣水", "蕴含神圣力量的清泉，能净化诅咒。"));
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
        << gearInstalled << "\n";

    ofs << player->getInventory().size() << "\n";
    for (const auto& pair : player->getInventory()) {
        ofs << pair.first << "\n";
    }

    std::cout << "💾 进度已成功保存至 " << filename << "\n";
}

void Game::loadGame(const std::string& filename) {
    std::ifstream ifs(filename);
    if (!ifs.is_open()) {
        std::cout << "未找到存档文件！\n";
        return;
    }

    std::string roomId;
    int hp, san, invCount;

    ifs >> roomId >> hp >> san >> isPurified >> waterDrained >> gearInstalled >> invCount;

    player->setCurrentRoomId(roomId);
    player->modifyHealth(hp - player->getHealth());
    player->addSanity(san - player->getSanity());

    for (int i = 0; i < invCount; ++i) {
        std::string itemId;
        ifs >> itemId;
        if (itemId == "iron_pipe") player->addItem(std::make_shared<Item>("iron_pipe", "生锈水管", "一根铁水管。"));
        if (itemId == "matchbox") player->addItem(std::make_shared<Item>("matchbox", "火柴盒", "火柴。"));
        if (itemId == "water_flask") player->addItem(std::make_shared<Item>("water_flask", "蓄水瓶", "蓄水瓶。"));
        if (itemId == "silver_coin") player->addItem(std::make_shared<Item>("silver_coin", "古老银币", "银币。"));
        if (itemId == "acid_flask") player->addItem(std::make_shared<Item>("acid_flask", "强酸试剂瓶", "强酸。"));
        if (itemId == "gold_gear") player->addItem(std::make_shared<Item>("gold_gear", "黄金齿轮", "齿轮。"));
        if (itemId == "master_key") player->addItem(std::make_shared<KeyItem>("master_key", "主钥匙", "主钥匙。", "exit"));
        if (itemId == "holy_water") player->addItem(std::make_shared<Item>("holy_water", "纯净圣水", "圣水。"));
    }

    std::cout << "📂 成功读取游戏进度！\n";
    rooms[player->getCurrentRoomId()]->displayRoomInfo();
}