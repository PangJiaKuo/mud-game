// Game.cpp

#include "Game.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

// ============================================================
// 游戏常量
// ============================================================

constexpr int SANITY_CONSUME_PER_MOVE = 1;
constexpr int TORCH_SANITY_BONUS = 20;
constexpr int HP_LOSS_IN_DARK = 15;
constexpr int DARK_AREA_SANITY_LOSS = 2;

const std::string CLOCK_PASSWORD = "4729";
const std::string ALTAR_PASSWORD = "123";

const std::string SAVE_FILE = "save.dat";


// ============================================================
// 存档顺序
// ============================================================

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


// ============================================================
// 房间黑暗等级
//
// 0 = 普通
// 1 = 黑暗
// 2 = 极暗
// ============================================================

int getDarknessLevel(
    const std::string& roomId)
{
    if (roomId == "well") {
        return 2;
    }

    if (roomId == "corridor") {
        return 1;
    }

    if (roomId == "clocktower") {
        return 1;
    }

    if (roomId == "altar") {
        return 2;
    }

    return 0;
}


// ============================================================
// UTF-8 简单显示宽度
// ============================================================

int displayWidth(
    const std::string& text)
{
    int width = 0;

    for (std::size_t i = 0;
         i < text.size();
         ++i)
    {
        const unsigned char c =
            static_cast<unsigned char>(text[i]);

        if ((c & 0x80U) == 0) {
            ++width;
            continue;
        }

        width += 2;

        int additionalBytes = 0;

        if ((c & 0xE0U) == 0xC0U) {
            additionalBytes = 1;
        }
        else if ((c & 0xF0U) == 0xE0U) {
            additionalBytes = 2;
        }
        else if ((c & 0xF8U) == 0xF0U) {
            additionalBytes = 3;
        }

        if (additionalBytes > 0) {
            const std::size_t skip =
                static_cast<std::size_t>(
                    additionalBytes
                );

            if (i + skip < text.size()) {
                i += skip;
            }
        }
    }

    return width;
}


// ============================================================
// 在 Item Map 中通过 ID / 名称寻找物品
// ============================================================

std::string findItemIdInMap(
    const std::unordered_map<
        std::string,
        std::shared_ptr<Item>>& itemMap,
    const std::string& input)
{
    if (input.empty()) {
        return {};
    }

    const auto directIt =
        itemMap.find(input);

    if (directIt != itemMap.end()) {
        return directIt->first;
    }

    for (const auto& [
             id,
             item
         ] : itemMap)
    {
        if (item &&
            item->getName() == input)
        {
            return id;
        }
    }

    return {};
}


// ============================================================
// 根据 ID 创建物品
// ============================================================

std::shared_ptr<Item> createItemById(
    const std::string& id)
{
    using Factory =
        std::function<
            std::shared_ptr<Item>()
        >;

    static const std::unordered_map<
        std::string,
        Factory
    > factory = {

        {
            "iron_pipe",
            [] {
                return std::make_shared<ToolItem>(
                    "iron_pipe",
                    "生锈水管",
                    "一根沉重的铁质水管，可以撬动机关。",
                    "撬动机械装置"
                );
            }
        },

        {
            "matchbox",
            [] {
                return std::make_shared<ToolItem>(
                    "matchbox",
                    "火柴盒",
                    "里面还有几根干燥可用的火柴。",
                    "点燃火把"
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
                return std::make_shared<KeyItem>(
                    "silver_coin",
                    "古老银币",
                    "刻有古老纹章的银币。",
                    "clocktower"
                );
            }
        },

        {
            "acid_flask",
            [] {
                return std::make_shared<Item>(
                    "acid_flask",
                    "强酸试剂瓶",
                    "具有强烈腐蚀性的液体，可以腐蚀铁链。"
                );
            }
        },

        {
            "gold_gear",
            [] {
                return std::make_shared<ToolItem>(
                    "gold_gear",
                    "黄金齿轮",
                    "雕刻精致、齿距异常精确的金质齿轮。",
                    "修复钟楼机械"
                );
            }
        },

        {
            "master_key",
            [] {
                return std::make_shared<KeyItem>(
                    "master_key",
                    "主钥匙",
                    "能够开启城堡最终大门的钥匙。",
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
                    "蕴含神圣力量的清泉，可以净化圣坛。"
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
                    "黄色晶体粉末，带有刺鼻气味。"
                );
            }
        },

        {
            "torch_unlit",
            [] {
                return std::make_shared<ToolItem>(
                    "torch_unlit",
                    "未点燃的简易火把",
                    "由破布和木枝制作的简易火把。",
                    "照亮黑暗区域"
                );
            }
        },

        {
            "torch_lit",
            [] {
                return std::make_shared<ToolItem>(
                    "torch_lit",
                    "燃烧的火把",
                    "火焰稳定地燃烧着，可以抵御黑暗。",
                    "抵御黑暗"
                );
            }
        },

        {
            "note",
            [] {
                return std::make_shared<ClueItem>(
                    "note",
                    "研究残页",
                    "一张关于炼金实验的残缺羊皮纸。",
                    "排水井取得的清水可以与硫磺发生反应，"
                    "生成能够腐蚀古老铁链的酸液。"
                );
            }
        },

        {
            "astronomy_note",
            [] {
                return std::make_shared<ClueItem>(
                    "astronomy_note",
                    "星象记录",
                    "一本被撕下来的星象观测记录。",
                    "四颗星辰依次对应第四、第七、第二、"
                    "第九个刻度。"
                );
            }
        },

        {
            "ritual_note",
            [] {
                return std::make_shared<ClueItem>(
                    "ritual_note",
                    "仪式残卷",
                    "关于时间与圣坛仪式的残卷。",
                    "旧日沉于左侧，当下停在中央，"
                    "尚未来临之日位于右侧。"
                );
            }
        }
    };


    const auto it =
        factory.find(id);

    if (it == factory.end()) {
        return nullptr;
    }

    return it->second();
}


// ============================================================
// 添加多个 inspect 别名
// ============================================================

void addInspectableAliases(
    Room& room,
    const std::string& detail,
    std::initializer_list<std::string> aliases)
{
    for (const auto& alias : aliases) {
        room.addInspectable(
            alias,
            detail
        );
    }
}


// ============================================================
// 非负整数读取
// ============================================================

bool parseNonNegativeInteger(
    std::istream& input,
    int& value)
{
    long long temp = 0;

    if (!(input >> temp)) {
        return false;
    }

    if (temp < 0 ||
        temp > std::numeric_limits<int>::max())
    {
        return false;
    }

    value = static_cast<int>(temp);

    return true;
}

} // namespace


// ============================================================
// 构造
// ============================================================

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

    player =
        std::make_unique<Player>(
            "cell",
            100,
            25
        );

    visitedRooms.insert(
        "cell"
    );
}


// ============================================================
// 配方
// ============================================================

void Game::initRecipes() {

    auto acid =
        std::make_shared<Item>(
            "acid_flask",
            "强酸试剂瓶",
            "具有强烈腐蚀性的液体，可以腐蚀铁链。"
        );

    craftingRecipes[
        {"water_flask", "sulfur"}
    ] = acid;

    craftingRecipes[
        {"sulfur", "water_flask"}
    ] = acid;


    auto torch =
        std::make_shared<ToolItem>(
            "torch_unlit",
            "未点燃的简易火把",
            "由破布和木枝制作的简易火把。",
            "照亮黑暗区域"
        );

    craftingRecipes[
        {"cloth", "wood_stick"}
    ] = torch;

    craftingRecipes[
        {"wood_stick", "cloth"}
    ] = torch;
}


// ============================================================
// 地图初始化
// ============================================================

void Game::initMap() {

    // --------------------------------------------------------
    // 囚室
    // --------------------------------------------------------

    auto cell =
        std::make_shared<Room>(
            "cell",
            "废弃囚室",
            "石墙冰冷潮湿，空气中弥漫着霉味。"
            "北面是一扇被铁条封死的大门。"
            "角落里有一张破旧的木床，"
            "南面通往地下排水井。"
        );


    addInspectableAliases(
        *cell,
        "床板已经腐朽。"
        "裂缝中似乎藏着一件可以撬动机关的东西。",
        {"木床", "bed"}
    );


    addInspectableAliases(
        *cell,
        "枯草堆虽然潮湿，里面似乎有一个防潮容器。",
        {"枯草", "hay"}
    );


    cell->addItem(
        std::make_shared<ToolItem>(
            "iron_pipe",
            "生锈水管",
            "一根沉重的铁质水管，可以撬动机关。",
            "撬动机械装置"
        )
    );


    cell->addItem(
        std::make_shared<ToolItem>(
            "matchbox",
            "火柴盒",
            "里面还有几根干燥可用的火柴。",
            "点燃火把"
        )
    );


    itemInspectableLinks["iron_pipe"] = {
        "木床",
        "bed"
    };


    itemInspectableLinks["matchbox"] = {
        "枯草",
        "hay"
    };


    // --------------------------------------------------------
    // 排水井
    // --------------------------------------------------------

    auto well =
        std::make_shared<Room>(
            "well",
            "地下排水井",
            "井底积满刺骨的黑水。"
            "空气阴冷得让人不由自主地屏住呼吸。"
            "墙上固定着一个巨大的生锈水阀。"
        );


    addInspectableAliases(
        *well,
        "水阀已经锈死。"
        "旁边有一条狭长的金属缝隙，"
        "似乎可以插入某种长条状工具。",
        {"生锈水阀", "valve"}
    );


    // --------------------------------------------------------
    // 长廊
    // --------------------------------------------------------

    auto corridor =
        std::make_shared<Room>(
            "corridor",
            "幽暗长廊",
            "长廊两侧挂满已经熄灭的壁灯。"
            "空气中有一种难以形容的腐朽气味。"
            "西边通往炼金工房，"
            "东边通往大图书馆，"
            "北面的尽头有一座古老的石雕机关门。"
        );


    addInspectableAliases(
        *corridor,
        "石雕的嘴部有一个银币大小的圆形凹槽。"
        "内部似乎连接着一套已经停止的机械结构。",
        {"石雕机关门", "statue"}
    );


    // --------------------------------------------------------
    // 图书馆
    // --------------------------------------------------------

    auto library =
        std::make_shared<Room>(
            "library",
            "大图书馆",
            "高耸的书架一直延伸到黑暗的天花板。"
            "空气中弥漫着陈旧纸张的气味。"
            "中央有一张积满灰尘的长桌。"
        );


    addInspectableAliases(
        *library,
        "一本古老星象古籍记载着："
        "真正重要的不是星辰的名字，"
        "而是它们依次停留的位置。",
        {"星象古籍", "book"}
    );


    addInspectableAliases(
        *library,
        "破损星图上仍能看见四个罗马数字："
        "IV、VII、II、IX。",
        {"星图", "map", "star_map"}
    );


    library->addItem(
        std::make_shared<ClueItem>(
            "note",
            "研究残页",
            "一张关于炼金实验的残缺羊皮纸。",
            "排水井取得的清水可以与硫磺发生反应，"
            "生成能够腐蚀古老铁链的酸液。"
        )
    );


    library->addItem(
        std::make_shared<ClueItem>(
            "astronomy_note",
            "星象记录",
            "一本被撕下来的星象观测记录。",
            "四颗星辰依次对应第四、第七、第二、"
            "第九个刻度。"
        )
    );


    library->addItem(
        std::make_shared<ClueItem>(
            "ritual_note",
            "仪式残卷",
            "关于时间与圣坛仪式的残卷。",
            "旧日沉于左侧，当下停在中央，"
            "尚未来临之日位于右侧。"
        )
    );


    library->addItem(
        std::make_shared<Item>(
            "cloth",
            "破布",
            "一块干燥的棉织破布。"
        )
    );


    library->addItem(
        std::make_shared<Item>(
            "wood_stick",
            "木枝",
            "结实的木质枝干。"
        )
    );


    // --------------------------------------------------------
    // 炼金工房
    // --------------------------------------------------------

    auto alchemy =
        std::make_shared<Room>(
            "alchemy",
            "炼金工房",
            "桌上摆满沾满残液的玻璃器皿。"
            "墙角有一个被厚重铁链缠绕的铁皮箱。"
            "空气里残留着刺鼻的硫磺味。"
        );


    addInspectableAliases(
        *alchemy,
        "古老铁链表面虽然已经严重锈蚀，"
        "却仍然异常坚固。"
        "旁边的实验记录暗示普通工具无法处理它。",
        {"铁皮箱", "chest"}
    );


    alchemy->addItem(
        std::make_shared<Item>(
            "sulfur",
            "硫磺粉末",
            "黄色晶体粉末，带有刺鼻气味。"
        )
    );


    // --------------------------------------------------------
    // 钟楼
    // --------------------------------------------------------

    auto clocktower =
        std::make_shared<Room>(
            "clocktower",
            "钟楼机房",
            "巨大的齿轮组已经停止。"
            "主轴上缺失了一个关键部件。"
            "旁边是一块布满刻度的密码盘。"
        );


    addInspectableAliases(
        *clocktower,
        "密码盘有九个刻度和四根指针。"
        "四根指针应该分别对应星象记录中的四个位置。",
        {"密码盘", "panel"}
    );


    addInspectableAliases(
        *clocktower,
        "主轴中央缺失了一个齿轮。"
        "齿轮槽周围刻着精密的金色花纹。",
        {"主轴", "shaft", "gear_slot"}
    );


    // --------------------------------------------------------
    // 圣坛
    // --------------------------------------------------------

    auto altar =
        std::make_shared<Room>(
            "altar",
            "仪式圣坛",
            "红色微光从石质地面下缓缓渗出。"
            "前方排列着三座石质火盆。"
            "北面是一扇布满黑色纹路的大门。"
        );


    addInspectableAliases(
        *altar,
        "三座火盆没有编号。"
        "但它们分别位于左、中、右三个位置，"
        "似乎与某种时间顺序有关。",
        {"火盆", "brazier"}
    );


    addInspectableAliases(
        *altar,
        "北面的大门没有普通钥匙孔。"
        "门缝后方似乎隐藏着复杂的机械锁。",
        {"大门", "door"}
    );


    // --------------------------------------------------------
    // 出口
    // --------------------------------------------------------

    auto exitRoom =
        std::make_shared<Room>(
            "exit",
            "城堡外庭院",
            "月光洒在你的脸上。"
            "清凉的夜风驱散了地下城堡的阴冷。"
            "前方终于出现属于自由的道路。"
        );


    // --------------------------------------------------------
    // 出口关系
    // --------------------------------------------------------

    cell->addExit(
        "south",
        "well"
    );

    well->addExit(
        "north",
        "cell"
    );


    cell->addExit(
        "north",
        "corridor",
        true,
        "iron_pipe"
    );

    corridor->addExit(
        "south",
        "cell"
    );


    corridor->addExit(
        "west",
        "alchemy"
    );

    alchemy->addExit(
        "east",
        "corridor"
    );


    corridor->addExit(
        "east",
        "library"
    );

    library->addExit(
        "west",
        "corridor"
    );


    corridor->addExit(
        "north",
        "clocktower",
        true,
        "silver_coin"
    );

    clocktower->addExit(
        "south",
        "corridor"
    );


    clocktower->addExit(
        "north",
        "altar",
        true,
        ""
    );

    altar->addExit(
        "south",
        "clocktower"
    );


    altar->addExit(
        "north",
        "exit",
        true,
        "master_key"
    );


    rooms["cell"] = cell;
    rooms["well"] = well;
    rooms["corridor"] = corridor;
    rooms["library"] = library;
    rooms["alchemy"] = alchemy;
    rooms["clocktower"] = clocktower;
    rooms["altar"] = altar;
    rooms["exit"] = exitRoom;
}


// ============================================================
// 游戏开始
// ============================================================

void Game::start() {

    std::cout
        << "=========================================================\n"
        << "     MUD 密室逃脱：Deep Dark Fantasy\n"
        << "=========================================================\n"
        << "你醒来时，发现自己身处一座废弃的地下城堡。\n"
        << "没有人知道这里发生过什么。\n"
        << "\n"
        << "help  - 查看指令\n"
        << "map   - 查看地图\n"
        << "status - 查看状态\n"
        << "look  - 查看当前房间\n"
        << "=========================================================\n";


    std::cout
        << "\n[当前目标]\n"
        << "找到离开废弃囚室的方法。\n";


    const auto roomIt =
        rooms.find(
            player->getCurrentRoomId()
        );

    if (roomIt != rooms.end()) {
        roomIt->second->displayRoomInfo();
    }


    std::string input;

    while (isRunning && !isEscaped) {

        if (!player ||
            player->getHealth() <= 0)
        {
            std::cout
                << "\n[GAME OVER]\n"
                << "你的体力已经耗尽。\n";
            break;
        }


        std::cout << "\n> ";


        if (!std::getline(
                std::cin,
                input))
        {
            break;
        }


        processCommand(input);
    }
}


// ============================================================
// 指令处理
// ============================================================

void Game::processCommand(
    const std::string& input)
{
    std::stringstream ss(input);

    std::string cmd;
    std::string arg1;
    std::string arg2;
    std::string arg3;

    ss >> cmd >> arg1 >> arg2 >> arg3;


    if (cmd.empty()) {
        std::cout
            << "请输入指令。\n";
        return;
    }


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


    // --------------------------------------------------------
    // help
    // --------------------------------------------------------

    if (cmd == "help" ||
        cmd == "h")
    {
        std::cout
            << "\n--- 指令列表 ---\n"
            << "n/s/e/w 或 north/south/east/west - 移动\n"
            << "look / l                         - 查看当前房间\n"
            << "map / m                          - 查看地图\n"
            << "inspect <目标>                   - 调查环境\n"
            << "take <物品>                      - 拾取物品\n"
            << "use <物品>                       - 使用物品\n"
            << "use <物品> <目标>                - 对指定目标使用\n"
            << "combine <物品1> <物品2>          - 合成物品\n"
            << "read <物品>                      - 阅读线索\n"
            << "input <代码>                     - 输入机关代码\n"
            << "inv / bag                        - 查看背包\n"
            << "status / st                      - 查看状态\n"
            << "save / load                      - 保存 / 读取\n"
            << "quit / q                         - 退出游戏\n";
        return;
    }


    // --------------------------------------------------------
    // map
    // --------------------------------------------------------

    if (cmd == "map" ||
        cmd == "m")
    {
        displayMap();
        return;
    }


    // --------------------------------------------------------
    // look
    // --------------------------------------------------------

    if (cmd == "look" ||
        cmd == "l")
    {
        const auto roomIt =
            rooms.find(
                player->getCurrentRoomId()
            );

        if (roomIt != rooms.end()) {
            roomIt->second->displayRoomInfo();
        }

        return;
    }


    // --------------------------------------------------------
    // inventory
    // --------------------------------------------------------

    if (cmd == "inv" ||
        cmd == "bag")
    {
        player->showInventory();
        return;
    }


    // --------------------------------------------------------
    // status
    // --------------------------------------------------------

    if (cmd == "status" ||
        cmd == "st")
    {
        player->showStatus();
        return;
    }


    // --------------------------------------------------------
    // save / load
    // --------------------------------------------------------

    if (cmd == "save") {
        saveGame(SAVE_FILE);
        return;
    }


    if (cmd == "load") {
        loadGame(SAVE_FILE);
        return;
    }


    // --------------------------------------------------------
    // quit
    // --------------------------------------------------------

    if (cmd == "quit" ||
        cmd == "q")
    {
        isRunning = false;
        return;
    }


    // --------------------------------------------------------
    // go
    // --------------------------------------------------------

    if (cmd == "go") {
        if (arg1.empty()) {
            std::cout
                << "用法：go <方向>\n";
            return;
        }

        handleGo(arg1);
        return;
    }


    // --------------------------------------------------------
    // take
    // --------------------------------------------------------

    if (cmd == "take") {
        if (arg1.empty()) {
            std::cout
                << "请指定要拾取的物品。\n";
            return;
        }

        handleTake(arg1);
        return;
    }


    // --------------------------------------------------------
    // inspect
    // --------------------------------------------------------

    if (cmd == "inspect") {
        if (arg1.empty()) {
            std::cout
                << "请指定要调查的目标。\n";
            return;
        }

        handleInspect(arg1);
        return;
    }


    // --------------------------------------------------------
    // use
    //
    // 支持：
    // use item
    // use item target
    // use item on target
    // --------------------------------------------------------

    if (cmd == "use") {

        if (arg1.empty()) {
            std::cout
                << "请指定要使用的物品。\n";
            return;
        }


        if (arg2 == "on") {
            handleUse(
                arg1,
                arg3
            );
        }
        else {
            handleUse(
                arg1,
                arg2
            );
        }

        return;
    }


    // --------------------------------------------------------
    // combine
    // --------------------------------------------------------

    if (cmd == "combine" ||
        cmd == "c")
    {
        if (arg1.empty() ||
            arg2.empty())
        {
            std::cout
                << "用法：combine <物品1> <物品2>\n";
            return;
        }

        handleCombine(
            arg1,
            arg2
        );

        return;
    }


    // --------------------------------------------------------
    // read
    // --------------------------------------------------------

    if (cmd == "read" ||
        cmd == "r")
    {
        if (arg1.empty()) {
            std::cout
                << "请指定要阅读的物品。\n";
            return;
        }

        handleRead(arg1);
        return;
    }


    // --------------------------------------------------------
    // input
    // --------------------------------------------------------

    if (cmd == "input" ||
        cmd == "i")
    {
        if (arg1.empty()) {
            std::cout
                << "请输入代码。\n";
            return;
        }

        handleInputCode(arg1);
        return;
    }


    // --------------------------------------------------------
    // 快捷方向
    // --------------------------------------------------------

    if (cmd == "n" ||
        cmd == "north" ||
        cmd == "北")
    {
        handleGo("north");
        return;
    }


    if (cmd == "s" ||
        cmd == "south" ||
        cmd == "南")
    {
        handleGo("south");
        return;
    }


    if (cmd == "e" ||
        cmd == "east" ||
        cmd == "东")
    {
        handleGo("east");
        return;
    }


    if (cmd == "w" ||
        cmd == "west" ||
        cmd == "西")
    {
        handleGo("west");
        return;
    }


    std::cout
        << "未知指令，输入 help 获取帮助。\n";
}


// ============================================================
// 移动
// ============================================================

void Game::handleGo(
    const std::string& direction)
{
    const auto currentRoomIt =
        rooms.find(
            player->getCurrentRoomId()
        );


    if (currentRoomIt == rooms.end()) {
        std::cout
            << "[错误] 当前房间不存在。\n";
        return;
    }


    auto& currentRoom =
        currentRoomIt->second;


    const std::string nextRoomId =
        currentRoom->getExit(
            direction
        );


    if (nextRoomId.empty()) {
        std::cout
            << "那个方向没有通路。\n";
        return;
    }


    if (rooms.find(nextRoomId) ==
        rooms.end())
    {
        std::cout
            << "[错误] 目标房间不存在。\n";
        return;
    }


    // --------------------------------------------------------
    // 锁门不再自动使用钥匙
    // --------------------------------------------------------

    if (currentRoom->isExitLocked(direction)) {

        const std::string requiredItem =
            currentRoom->getExitKeyId(direction);


        if (requiredItem.empty()) {
            std::cout
                << "[门] "
                << "这条道路被某种机关封锁。\n"
                << "请先找到开启机关的方法。\n";
            return;
        }


        if (requiredItem == "iron_pipe") {
            std::cout
                << "[门] "
                << "北面的铁栅被锁住了。"
                << "你可以尝试在当前环境中寻找适合"
                << "生锈水管的机关。\n";
        }
        else if (requiredItem == "silver_coin") {
            std::cout
                << "[门] "
                << "石雕机关门仍然关闭。"
                << "你可以尝试：use silver_coin\n";
        }
        else if (requiredItem == "master_key") {
            std::cout
                << "[门] "
                << "这是一扇真正的大门。"
                << "你需要主钥匙。\n";
        }
        else {
            std::cout
                << "[门] "
                << "这扇门需要特定物品才能打开。\n";
        }

        return;
    }


    // --------------------------------------------------------
    // 移动消耗基础 Sanity
    // --------------------------------------------------------

    player->consumeSanity(
        SANITY_CONSUME_PER_MOVE
    );


    // --------------------------------------------------------
    // 黑暗机制
    // --------------------------------------------------------

    const int darkness =
        getDarknessLevel(
            nextRoomId
        );


    const bool hasLitTorch =
        player->hasItem(
            "torch_lit"
        );


    if (darkness > 0 &&
        !hasLitTorch)
    {
        const int additionalLoss =
            darkness *
            DARK_AREA_SANITY_LOSS;


        player->consumeSanity(
            additionalLoss
        );


        std::cout
            << "\n[黑暗]\n"
            << "没有火光，你在黑暗中摸索前进。\n"
            << "Sanity -"
            << additionalLoss
            << "\n";


        if (player->getSanity() <= 0) {

            std::cout
                << "[恐慌]\n"
                << "你的精神彻底崩溃。"
                << "某种东西从黑暗中擦过你的身体。\n"
                << "HP -"
                << HP_LOSS_IN_DARK
                << "\n";


            player->modifyHealth(
                -HP_LOSS_IN_DARK
            );
        }
    }


    if (player->getHealth() <= 0) {
        std::cout
            << "[GAME OVER]\n"
            << "你倒在了黑暗之中。\n";
        return;
    }


    player->setCurrentRoomId(
        nextRoomId
    );


    visitedRooms.insert(
        nextRoomId
    );


    // --------------------------------------------------------
    // 动态目标
    // --------------------------------------------------------

    if (nextRoomId == "well" &&
        !waterDrained)
    {
        std::cout
            << "\n[当前目标]\n"
            << "找到排空排水井的方法。\n";
    }
    else if (nextRoomId == "corridor" &&
             !gearInstalled)
    {
        std::cout
            << "\n[当前目标]\n"
            << "探索长廊两侧，寻找线索与工具。\n";
    }
    else if (nextRoomId == "clocktower" &&
             !gearInstalled)
    {
        std::cout
            << "\n[当前目标]\n"
            << "找到适合钟楼主轴的齿轮，"
            << "并理解密码盘的线索。\n";
    }
    else if (nextRoomId == "altar" &&
             !altarOpened)
    {
        std::cout
            << "\n[当前目标]\n"
            << "推导圣坛火盆的正确顺序。\n";
    }


    // --------------------------------------------------------
    // 进入出口
    // --------------------------------------------------------

    if (nextRoomId == "exit") {

        isEscaped = true;


        const auto exitIt =
            rooms.find("exit");


        if (exitIt != rooms.end()) {
            exitIt->second->displayRoomInfo();
        }


        if (isPurified) {
            std::cout
                << "\n========================================\n"
                << "[完美结局]\n"
                << "你不仅逃出了城堡，还彻底净化了圣坛。\n"
                << "纠缠这片土地多年的诅咒终于消散。\n"
                << "========================================\n";
        }
        else {
            std::cout
                << "\n========================================\n"
                << "[逃脱结局]\n"
                << "你成功逃离了地下城堡。\n"
                << "但回头望去时，圣坛方向依然闪着微弱红光。\n"
                << "========================================\n";
        }
    }
}


// ============================================================
// 拾取
// ============================================================

void Game::handleTake(
    const std::string& itemInput)
{
    const auto roomIt =
        rooms.find(
            player->getCurrentRoomId()
        );


    if (roomIt == rooms.end()) {
        std::cout
            << "[错误] 当前房间不存在。\n";
        return;
    }


    auto& room =
        roomIt->second;


    const std::string itemId =
        findItemIdInMap(
            room->getItemsMap(),
            itemInput
        );


    if (itemId.empty()) {
        std::cout
            << "这里没有这个物品："
            << itemInput
            << "\n";
        return;
    }


    auto item =
        room->removeItem(
            itemId
        );


    if (!item) {
        std::cout
            << "[错误] 无法拾取该物品。\n";
        return;
    }


    player->addItem(
        item
    );


    updateInspectablesAfterItemTaken(
        itemId,
        room->getId()
    );


    if (itemId == "iron_pipe") {
        std::cout
            << "[提示] "
            << "它看起来适合处理某种机械装置。\n";
    }
    else if (itemId == "matchbox") {
        std::cout
            << "[提示] "
            << "也许可以用来点燃某种东西。\n";
    }
    else if (itemId == "silver_coin") {
        std::cout
            << "[提示] "
            << "某个机关似乎正在等待一枚特殊硬币。\n";
    }
}


// ============================================================
// 物品取走后的 inspect 更新
// ============================================================

void Game::updateInspectablesAfterItemTaken(
    const std::string& itemId,
    const std::string& roomId)
{
    const auto linkIt =
        itemInspectableLinks.find(
            itemId
        );


    if (linkIt ==
        itemInspectableLinks.end())
    {
        return;
    }


    const auto roomIt =
        rooms.find(roomId);


    if (roomIt ==
        rooms.end())
    {
        return;
    }


    Room& room =
        *roomIt->second;


    for (const auto& alias :
         linkIt->second)
    {
        room.updateInspectable(
            alias,
            "这里已经空空如也。"
            "里面的物品已经被你拿走了。"
        );
    }
}


// ============================================================
// inspect
// ============================================================

void Game::handleInspect(
    const std::string& target)
{
    const auto roomIt =
        rooms.find(
            player->getCurrentRoomId()
        );


    if (roomIt == rooms.end()) {
        std::cout
            << "[错误] 当前房间不存在。\n";
        return;
    }


    const std::string result =
        roomIt->second->inspect(
            target
        );


    if (!result.empty()) {
        std::cout
            << "\n[观察]\n"
            << result
            << "\n";
    }
    else {
        std::cout
            << "这里没有“"
            << target
            << "”可以观察。\n";
    }
}


// ============================================================
// use
//
// 支持两种方式：
//
// 1. use silver_coin
//    自动寻找唯一目标，并询问确认。
//
// 2. use silver_coin statue
//    直接指定目标。
//
// 也支持：
// use silver_coin on statue
// ============================================================

void Game::handleUse(
    const std::string& itemInput,
    const std::string& targetInput)
{
    const std::string itemId =
        findItemIdInMap(
            player->getInventory(),
            itemInput
        );


    if (itemId.empty()) {
        std::cout
            << "你的背包里没有 "
            << itemInput
            << "。\n";
        return;
    }


    const auto item =
        player->getItem(
            itemId
        );


    if (!item) {
        std::cout
            << "[错误] 无法找到物品。\n";
        return;
    }


    const std::string roomId =
        player->getCurrentRoomId();


    // ========================================================
    // 已点燃火把
    // ========================================================

    if (itemId == "torch_lit") {
        std::cout
            << "你举起燃烧的火把。\n"
            << "温暖的火光照亮了周围。\n";
        return;
    }


    // ========================================================
    // 未点燃火把
    // ========================================================

    if (itemId == "torch_unlit") {

        if (!player->hasItem("matchbox")) {
            std::cout
                << "你拿起未点燃的火把。\n"
                << "但你没有可以使用的火柴。\n";
            return;
        }


        std::cout
            << "你拿起未点燃的火把。\n"
            << "你的火柴盒中还有可用的火柴。\n"
            << "将火把点燃？(y/n) ";


        std::string answer;

        if (!std::getline(
                std::cin,
                answer))
        {
            return;
        }


        if (answer != "y" &&
            answer != "Y")
        {
            std::cout
                << "你放下了火把。\n";
            return;
        }


        player->removeItem(
            "torch_unlit"
        );

        player->removeItem(
            "matchbox"
        );

        player->addItemSilently(
            std::make_shared<ToolItem>(
                "torch_lit",
                "燃烧的火把",
                "火焰稳定地燃烧着，可以抵御黑暗。",
                "抵御黑暗"
            )
        );


        player->addSanity(
            TORCH_SANITY_BONUS
        );


        std::cout
            << "\n[火把]\n"
            << "你用火柴点燃了手中的火把。\n"
            << "周围的黑暗被火光驱散。\n"
            << "Sanity +"
            << TORCH_SANITY_BONUS
            << "\n";

        return;
    }


    // ========================================================
    // 火柴盒
    //
    // 为了方便玩家，也允许 use matchbox。
    // ========================================================

    if (itemId == "matchbox" &&
        player->hasItem("torch_unlit"))
    {
        std::cout
            << "火柴可以点燃你手中的未点燃火把。\n"
            << "现在点燃？(y/n) ";


        std::string answer;

        if (!std::getline(
                std::cin,
                answer))
        {
            return;
        }


        if (answer != "y" &&
            answer != "Y")
        {
            std::cout
                << "你收起了火柴。\n";
            return;
        }


        player->removeItem(
            "torch_unlit"
        );

        player->removeItem(
            "matchbox"
        );


        player->addItemSilently(
            std::make_shared<ToolItem>(
                "torch_lit",
                "燃烧的火把",
                "火焰稳定地燃烧着，可以抵御黑暗。",
                "抵御黑暗"
            )
        );


        player->addSanity(
            TORCH_SANITY_BONUS
        );


        std::cout
            << "\n[火把]\n"
            << "火焰燃起了。\n"
            << "你终于拥有了真正的光源。\n"
            << "Sanity +"
            << TORCH_SANITY_BONUS
            << "\n";

        return;
    }


    // ========================================================
    // 已知适配目标
    // ========================================================

    std::vector<std::string> targets;


    // --------------------------------------------------------
    // 生锈水管 → 排水井水阀
    // --------------------------------------------------------

    if (itemId == "iron_pipe" &&
        roomId == "well" &&
        !waterDrained)
    {
        targets.push_back("valve");
    }


    // --------------------------------------------------------
    // 银币 → 长廊石雕机关门
    // --------------------------------------------------------

    if (itemId == "silver_coin" &&
        roomId == "corridor")
    {
        const auto corridorIt =
            rooms.find("corridor");

        if (corridorIt != rooms.end() &&
            corridorIt->second->isExitLocked("north"))
        {
            targets.push_back("statue");
        }
    }


    // --------------------------------------------------------
    // 强酸 → 炼金工房铁皮箱
    // --------------------------------------------------------

    if (itemId == "acid_flask" &&
        roomId == "alchemy")
    {
        const auto alchemyIt =
            rooms.find("alchemy");

        if (alchemyIt != rooms.end() &&
            !alchemyIt->second->getItem("gold_gear"))
        {
            targets.push_back("chest");
        }
    }


    // --------------------------------------------------------
    // 黄金齿轮 → 钟楼主轴
    // --------------------------------------------------------

    if (itemId == "gold_gear" &&
        roomId == "clocktower" &&
        !gearInstalled)
    {
        targets.push_back("shaft");
    }


    // --------------------------------------------------------
    // 圣水 → 圣坛
    // --------------------------------------------------------

    if (itemId == "holy_water" &&
        roomId == "altar" &&
        !isPurified)
    {
        targets.push_back("altar");
    }

    if (!targetInput.empty()) {

        const std::string normalizedTarget =
            targetInput;


        bool validTarget = false;


        for (const auto& target :
             targets)
        {
            if (target == normalizedTarget) {
                validTarget = true;
                break;
            }
        }


        // 支持中文名称。
        if (!validTarget) {

            if (itemId == "silver_coin" &&
                roomId == "corridor" &&
                (normalizedTarget == "石雕机关门" ||
                 normalizedTarget == "statue"))
            {
                validTarget = true;
            }

            if (itemId == "iron_pipe" &&
                roomId == "well" &&
                (normalizedTarget == "生锈水阀" ||
                 normalizedTarget == "valve"))
            {
                validTarget = true;
            }

            if (itemId == "acid_flask" &&
                roomId == "alchemy" &&
                (normalizedTarget == "铁皮箱" ||
                 normalizedTarget == "chest"))
            {
                validTarget = true;
            }

            if (itemId == "gold_gear" &&
                roomId == "clocktower" &&
                (normalizedTarget == "主轴" ||
                 normalizedTarget == "shaft" ||
                 normalizedTarget == "gear_slot"))
            {
                validTarget = true;
            }

            if (itemId == "holy_water" &&
                roomId == "altar" &&
                normalizedTarget == "圣坛")
            {
                validTarget = true;
            }
        }


        if (!validTarget) {
            std::cout
                << "这个物品无法用于目标“"
                << targetInput
                << "”。\n";
            return;
        }
    }
    else {

        // ====================================================
        // 没有指定目标：
        // 自动识别唯一目标并询问确认。
        // ====================================================

        if (targets.empty()) {
            item->use();
            return;
        }


        if (targets.size() > 1) {
            std::cout
                << "这个物品目前有多个可能的使用目标，"
                << "请明确指定目标。\n";
            return;
        }
    }


    // ========================================================
    // 自动识别出的目标
    // ========================================================

    std::string target =
        targetInput;


    if (target.empty() &&
        targets.size() == 1)
    {
        target =
            targets.front();


        std::string targetName =
            target;


        if (target == "valve") {
            targetName = "生锈水阀";
        }
        else if (target == "statue") {
            targetName = "石雕机关门";
        }
        else if (target == "chest") {
            targetName = "铁皮箱";
        }
        else if (target == "shaft") {
            targetName = "钟楼主轴";
        }
        else if (target == "altar") {
            targetName = "邪恶圣坛";
        }


        std::cout
            << "你准备将【"
            << item->getName()
            << "】用于【"
            << targetName
            << "】。\n"
            << "确认使用？(y/n) ";


        std::string answer;

        if (!std::getline(
                std::cin,
                answer))
        {
            return;
        }


        if (answer != "y" &&
            answer != "Y")
        {
            std::cout
                << "你取消了操作。\n";
            return;
        }
    }


    // ========================================================
    // 生锈水管 → 水阀
    // ========================================================

    if (itemId == "iron_pipe" &&
        roomId == "well" &&
        target == "valve")
    {
        waterDrained = true;


        std::cout
            << "\n[机关]\n"
            << "你将生锈水管插入水阀。\n"
            << "全身发力——\n"
            << "\n"
            << "咔。\n"
            << "\n"
            << "水阀终于转动。\n"
            << "黑水迅速向下退去。\n"
            << "井底露出了新的东西。\n";


        auto wellIt =
            rooms.find("well");


        if (wellIt != rooms.end()) {

            wellIt->second->addItem(
                std::make_shared<Item>(
                    "water_flask",
                    "蓄水瓶",
                    "装满清水的玻璃瓶。"
                )
            );


            wellIt->second->addItem(
                std::make_shared<KeyItem>(
                    "silver_coin",
                    "古老银币",
                    "刻有古老纹章的银币。",
                    "clocktower"
                )
            );


            addInspectableAliases(
                *wellIt->second,
                "水阀已经被打开。"
                "井底的黑水已经全部排空。",
                {"生锈水阀", "valve"}
            );
        }


        std::cout
            << "\n[当前目标]\n"
            << "收集井底的物品，并调查长廊里的石雕。\n";

        return;
    }


    // ========================================================
    // 银币 → 石雕
    // ========================================================

    if (itemId == "silver_coin" &&
        roomId == "corridor" &&
        target == "statue")
    {
        std::cout
            << "\n[机关]\n"
            << "你将古老银币嵌入石雕的嘴部。\n"
            << "\n"
            << "咔哒——\n"
            << "\n"
            << "石雕内部传来沉重的齿轮声。\n"
            << "北面的道路缓缓开启。\n";


        auto corridorIt =
            rooms.find("corridor");


        if (corridorIt != rooms.end()) {
            corridorIt->second->unlockExit(
                "north"
            );


            addInspectableAliases(
                *corridorIt->second,
                "银币已经嵌入石雕。"
                "内部机关正在缓慢运转。",
                {"石雕机关门", "statue"}
            );
        }


        player->removeItem(
            "silver_coin"
        );

        return;
    }


    // ========================================================
    // 强酸 → 铁皮箱
    // ========================================================

    if (itemId == "acid_flask" &&
        roomId == "alchemy" &&
        target == "chest")
    {
        auto alchemyIt =
            rooms.find("alchemy");


        if (alchemyIt == rooms.end()) {
            return;
        }


        std::cout
            << "\n[酸液]\n"
            << "你把强酸缓缓倒在铁链上。\n"
            << "铁链冒出白烟。\n"
            << "几秒后，最后一截锁链断裂。\n"
            << "\n"
            << "铁皮箱被打开了。\n";


        alchemyIt->second->addItem(
            std::make_shared<ToolItem>(
                "gold_gear",
                "黄金齿轮",
                "雕刻精致、齿距异常精确的金质齿轮。",
                "修复钟楼机械"
            )
        );


        player->removeItem(
            "acid_flask"
        );


        addInspectableAliases(
            *alchemyIt->second,
            "铁皮箱已经打开。"
            "内部只剩下一层细灰。",
            {"铁皮箱", "chest"}
        );


        std::cout
            << "[提示] "
            << "黄金齿轮看起来属于某种大型机械。\n";

        return;
    }


    // ========================================================
    // 黄金齿轮 → 主轴
    // ========================================================

    if (itemId == "gold_gear" &&
        roomId == "clocktower" &&
        target == "shaft")
    {
        gearInstalled = true;


        std::cout
            << "\n[钟楼机关]\n"
            << "你将黄金齿轮嵌入主轴。\n"
            << "\n"
            << "咔——咔——咔——\n"
            << "\n"
            << "沉睡多年的钟楼机械重新开始转动。\n"
            << "密码盘随之亮起。\n";


        player->removeItem(
            "gold_gear"
        );


        auto clocktowerIt =
            rooms.find("clocktower");


        if (clocktowerIt != rooms.end()) {

            addInspectableAliases(
                *clocktowerIt->second,
                "密码盘已经启动。"
                "九个刻度中，四个位置等待正确的星象顺序。",
                {"密码盘", "panel"}
            );


            addInspectableAliases(
                *clocktowerIt->second,
                "黄金齿轮已经安装。"
                "钟楼主轴正在正常运转。",
                {"主轴", "shaft", "gear_slot"}
            );
        }


        std::cout
            << "\n[当前目标]\n"
            << "根据图书馆中的星象线索，"
            << "推导钟楼密码。\n";

        return;
    }


    // ========================================================
    // 圣水 → 圣坛
    // ========================================================

    if (itemId == "holy_water" &&
        roomId == "altar" &&
        target == "altar")
    {
        isPurified = true;


        std::cout
            << "\n[净化]\n"
            << "你将圣水洒向圣坛中央。\n"
            << "\n"
            << "红光剧烈闪烁。\n"
            << "石壁上的黑色纹路迅速褪去。\n"
            << "\n"
            << "圣坛终于归于寂静。\n"
            << "缠绕这片土地的诅咒被彻底净化。\n";


        player->removeItem(
            "holy_water"
        );


        auto altarIt =
            rooms.find("altar");


        if (altarIt != rooms.end()) {
            addInspectableAliases(
                *altarIt->second,
                "圣坛已经被净化。"
                "原本的红色微光已经彻底消失。",
                {"火盆", "brazier"}
            );
        }


        std::cout
            << "\n[隐藏目标完成]\n"
            << "你已经满足完美结局条件。\n";

        return;
    }


    // ========================================================
    // 没有匹配成功
    // ========================================================

    item->use();
}


// ============================================================
// 合成
// ============================================================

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


    if (id1.empty() ||
        id2.empty())
    {
        std::cout
            << "你背包里没有这两种物品。\n";
        return;
    }


    if (id1 == id2) {
        std::cout
            << "同一件物品不能和自己组合。\n";
        return;
    }


    const auto recipeIt =
        craftingRecipes.find(
            std::make_pair(id1, id2)
        );


    if (recipeIt ==
        craftingRecipes.end())
    {
        std::cout
            << "这两种物品无法组合在一起。\n";
        return;
    }


    if (!recipeIt->second) {
        std::cout
            << "[错误] 配方结果无效。\n";
        return;
    }


    if ((id1 == "water_flask" &&
         id2 == "sulfur") ||
        (id1 == "sulfur" &&
         id2 == "water_flask"))
    {
        std::cout
            << "\n[炼金]\n"
            << "你将清水倒入实验容器。\n"
            << "加入硫磺后，液体迅速变得浑浊。\n"
            << "强烈的酸性气味扑面而来。\n";
    }
    else if ((id1 == "cloth" &&
              id2 == "wood_stick") ||
             (id1 == "wood_stick" &&
              id2 == "cloth"))
    {
        std::cout
            << "\n[制作]\n"
            << "你将破布牢牢缠在木枝上。\n"
            << "一支简易火把制作完成。\n";
    }


    player->removeItem(id1);
    player->removeItem(id2);


    player->addItem(
        recipeIt->second
    );
}


// ============================================================
// 阅读
// ============================================================

void Game::handleRead(
    const std::string& itemInput)
{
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
        player->getItem(
            itemId
        );


    if (!item) {
        std::cout
            << "[错误] 无法找到该物品。\n";
        return;
    }


    if (item->getType() !=
        ItemType::CLUE)
    {
        std::cout
            << "这件物品上没有可以阅读的文字。\n";
        return;
    }


    const auto clue =
        std::dynamic_pointer_cast<
            ClueItem>(item);


    if (!clue) {
        std::cout
            << "[错误] 线索数据异常。\n";
        return;
    }


    std::cout
        << "\n[阅读："
        << clue->getName()
        << "]\n"
        << clue->getReadText()
        << "\n";


    if (itemId == "astronomy_note") {
        std::cout
            << "\n[提示]\n"
            << "把罗马数字转换成阿拉伯数字，"
            << "并保持原本的顺序。\n";
    }
    else if (itemId == "ritual_note") {
        std::cout
            << "\n[提示]\n"
            << "把过去、现在、未来分别对应到左、中、右。\n";
    }
}


// ============================================================
// 密码
// ============================================================

void Game::handleInputCode(
    const std::string& code)
{
    const std::string roomId =
        player->getCurrentRoomId();


    // --------------------------------------------------------
    // 钟楼
    // --------------------------------------------------------

    if (roomId == "clocktower") {

        if (!gearInstalled) {
            std::cout
                << "密码盘还没有启动。\n"
                << "需要先安装缺失的黄金齿轮。\n";
            return;
        }


        if (code == CLOCK_PASSWORD) {

            std::cout
                << "\n[密码盘]\n"
                << "你依次输入四个数字。\n"
                << "\n"
                << "4 —— 7 —— 2 —— 9\n"
                << "\n"
                << "咔哒。\n"
                << "四根指针同时归位。\n"
                << "北面的巨大闸门缓缓升起。\n";


            auto clocktowerIt =
                rooms.find(
                    "clocktower"
                );


            if (clocktowerIt !=
                rooms.end())
            {
                clocktowerIt->second->unlockExit(
                    "north"
                );


                addInspectableAliases(
                    *clocktowerIt->second,
                    "密码输入正确。"
                    "通往仪式圣坛的道路已经开启。",
                    {"密码盘", "panel"}
                );
            }


            std::cout
                << "\n[当前目标]\n"
                << "进入仪式圣坛，"
                << "破解最终机关。\n";
        }
        else {
            std::cout
                << "密码不正确。\n"
                << "四根指针全部回到原位。\n"
                << "也许你还没有真正理解星象记录。\n";
        }

        return;
    }


    // --------------------------------------------------------
    // 圣坛
    // --------------------------------------------------------

    if (roomId == "altar") {

        if (code != ALTAR_PASSWORD) {

            std::cout
                << "\n三座火盆同时熄灭。\n"
                << "空气中传来低沉的嘲笑声。\n"
                << "这个顺序似乎不对。\n";

            return;
        }


        if (altarOpened) {
            std::cout
                << "圣坛已经开启过了。\n";
            return;
        }


        altarOpened = true;


        std::cout
            << "\n[仪式]\n"
            << "你按照推导出的时间顺序点燃三座火盆。\n"
            << "\n"
            << "左。\n"
            << "中。\n"
            << "右。\n"
            << "\n"
            << "红光迅速消退。\n"
            << "圣坛中央的石台缓缓升起。\n"
            << "\n"
            << "上面出现了【主钥匙】和【纯净圣水】。\n";


        auto altarIt =
            rooms.find("altar");


        if (altarIt != rooms.end()) {

            altarIt->second->addItem(
                std::make_shared<KeyItem>(
                    "master_key",
                    "主钥匙",
                    "能够开启城堡最终大门的钥匙。",
                    "exit"
                )
            );


            altarIt->second->addItem(
                std::make_shared<Item>(
                    "holy_water",
                    "纯净圣水",
                    "蕴含神圣力量，可以净化圣坛。"
                )
            );


            addInspectableAliases(
                *altarIt->second,
                "石台已经升起。"
                "钥匙与圣水就在上面。",
                {"火盆", "brazier"}
            );
        }


        std::cout
            << "\n[当前目标]\n"
            << "拿取主钥匙后可以直接逃脱。"
            << "若想获得完美结局，可以尝试净化圣坛。\n";

        return;
    }


    std::cout
        << "当前房间没有可以输入密码的机关。\n";
}


// ============================================================
// 保存
// ============================================================

void Game::saveGame(
    const std::string& filename)
{
    if (!player) {
        std::cout
            << "保存失败：玩家对象不存在。\n";
        return;
    }


    std::ofstream ofs(
        filename,
        std::ios::out |
        std::ios::trunc
    );


    if (!ofs.is_open()) {
        std::cout
            << "保存存档失败。\n";
        return;
    }


    ofs
        << player->getCurrentRoomId() << '\n'
        << player->getHealth() << '\n'
        << player->getSanity() << '\n'
        << isPurified << '\n'
        << waterDrained << '\n'
        << gearInstalled << '\n'
        << altarOpened << '\n';


    std::vector<std::string> inventoryIds;


    for (const auto& [
             id,
             item
         ] : player->getInventory())
    {
        if (item) {
            inventoryIds.push_back(id);
        }
    }


    std::sort(
        inventoryIds.begin(),
        inventoryIds.end()
    );


    ofs
        << inventoryIds.size()
        << '\n';


    for (const auto& id :
         inventoryIds)
    {
        ofs
            << id
            << '\n';
    }


    // 房间物品。
    ofs
        << SAVE_ROOM_IDS.size()
        << '\n';


    for (const auto& roomId :
         SAVE_ROOM_IDS)
    {
        const auto roomIt =
            rooms.find(roomId);


        if (roomIt == rooms.end()) {
            continue;
        }


        std::vector<std::string> itemIds;


        for (const auto& [
                 itemId,
                 item
             ] : roomIt->second->getItemsMap())
        {
            if (item) {
                itemIds.push_back(itemId);
            }
        }


        std::sort(
            itemIds.begin(),
            itemIds.end()
        );


        ofs
            << roomId
            << ' '
            << itemIds.size()
            << '\n';


        for (const auto& itemId :
             itemIds)
        {
            ofs
                << itemId
                << '\n';
        }
    }


    // 门锁。
    ofs
        << SAVE_ROOM_IDS.size()
        << '\n';


    for (const auto& roomId :
         SAVE_ROOM_IDS)
    {
        const auto roomIt =
            rooms.find(roomId);


        if (roomIt == rooms.end()) {
            continue;
        }


        ofs
            << roomId;


        for (const auto& direction :
             DIRECTIONS)
        {
            ofs
                << ' '
                << roomIt->second->isExitLocked(
                       direction
                   );
        }


        ofs
            << '\n';
    }


    // 探索记录。
    std::vector<std::string> visited(
        visitedRooms.begin(),
        visitedRooms.end()
    );


    std::sort(
        visited.begin(),
        visited.end()
    );


    ofs
        << visited.size()
        << '\n';


    for (const auto& roomId :
         visited)
    {
        ofs
            << roomId
            << '\n';
    }


    if (!ofs.good()) {
        std::cout
            << "保存过程中发生写入错误。\n";
        return;
    }


    std::cout
        << "[保存] 游戏进度已保存至 "
        << filename
        << "\n";
}


// ============================================================
// 读取
// ============================================================

void Game::loadGame(
    const std::string& filename)
{
    if (!player) {
        std::cout
            << "读取失败：玩家对象不存在。\n";
        return;
    }


    std::ifstream ifs(filename);


    if (!ifs.is_open()) {
        std::cout
            << "未找到存档文件。\n";
        return;
    }


    std::string roomId;

    int hp = 0;
    int sanity = 0;

    bool purified = false;
    bool drained = false;
    bool gear = false;
    bool altarOpenedState = false;

    int inventoryCount = 0;
    int roomCount = 0;


    ifs
        >> roomId
        >> hp
        >> sanity
        >> purified
        >> drained
        >> gear
        >> altarOpenedState;


    if (ifs.fail()) {
        std::cout
            << "存档格式错误：玩家状态读取失败。\n";
        return;
    }


    if (rooms.find(roomId) ==
        rooms.end())
    {
        std::cout
            << "存档格式错误：当前房间不存在。\n";
        return;
    }


    if (!parseNonNegativeInteger(
            ifs,
            inventoryCount))
    {
        std::cout
            << "存档格式错误：背包数量无效。\n";
        return;
    }


    std::vector<
        std::shared_ptr<Item>
    > loadedInventory;


    for (int i = 0;
         i < inventoryCount;
         ++i)
    {
        std::string itemId;


        if (!(ifs >> itemId)) {
            std::cout
                << "存档格式错误："
                << "背包物品读取失败。\n";
            return;
        }


        auto item =
            createItemById(itemId);


        if (item) {
            loadedInventory.push_back(item);
        }
    }


    if (!parseNonNegativeInteger(
            ifs,
            roomCount))
    {
        std::cout
            << "存档格式错误：房间数量无效。\n";
        return;
    }


    struct LoadedRoomData {
        std::string roomId;

        std::vector<
            std::shared_ptr<Item>
        > items;
    };


    std::vector<
        LoadedRoomData
    > loadedRooms;


    for (int i = 0;
         i < roomCount;
         ++i)
    {
        std::string loadedRoomId;
        int itemCount = 0;


        if (!(ifs >> loadedRoomId) ||
            !parseNonNegativeInteger(
                ifs,
                itemCount))
        {
            std::cout
                << "存档格式错误：房间数据读取失败。\n";
            return;
        }


        LoadedRoomData roomData;
        roomData.roomId =
            loadedRoomId;


        for (int j = 0;
             j < itemCount;
             ++j)
        {
            std::string itemId;


            if (!(ifs >> itemId)) {
                std::cout
                    << "存档格式错误：房间物品读取失败。\n";
                return;
            }


            auto item =
                createItemById(itemId);


            if (item) {
                roomData.items.push_back(item);
            }
        }


        if (rooms.find(loadedRoomId) !=
            rooms.end())
        {
            loadedRooms.push_back(
                std::move(roomData)
            );
        }
    }


    int lockRoomCount = 0;


    if (!parseNonNegativeInteger(
            ifs,
            lockRoomCount))
    {
        std::cout
            << "存档格式错误：门锁数量无效。\n";
        return;
    }


    struct LoadedLockData {
        std::string roomId;

        std::unordered_map<
            std::string,
            bool
        > locks;
    };


    std::vector<
        LoadedLockData
    > loadedLocks;


    for (int i = 0;
         i < lockRoomCount;
         ++i)
    {
        std::string loadedRoomId;


        if (!(ifs >> loadedRoomId)) {
            std::cout
                << "存档格式错误："
                << "门锁房间读取失败。\n";
            return;
        }


        LoadedLockData lockData;
        lockData.roomId =
            loadedRoomId;


        for (const auto& direction :
             DIRECTIONS)
        {
            bool locked = false;


            if (!(ifs >> locked)) {
                std::cout
                    << "存档格式错误："
                    << "门锁状态读取失败。\n";
                return;
            }


            lockData.locks[
                direction
            ] = locked;
        }


        loadedLocks.push_back(
            std::move(lockData)
        );
    }


    int visitedCount = 0;


    if (!parseNonNegativeInteger(
            ifs,
            visitedCount))
    {
        std::cout
            << "存档格式错误："
            << "访问记录数量无效。\n";
        return;
    }


    std::unordered_set<
        std::string
    > loadedVisited;


    for (int i = 0;
         i < visitedCount;
         ++i)
    {
        std::string visitedRoomId;


        if (!(ifs >> visitedRoomId)) {
            std::cout
                << "存档格式错误："
                << "访问记录读取失败。\n";
            return;
        }


        if (rooms.find(visitedRoomId) !=
            rooms.end())
        {
            loadedVisited.insert(
                visitedRoomId
            );
        }
    }


    // ========================================================
    // 正式覆盖游戏状态
    // ========================================================

    isPurified = purified;
    waterDrained = drained;
    gearInstalled = gear;
    altarOpened = altarOpenedState;

    isEscaped = false;
    isRunning = true;


    player->setCurrentRoomId(
        roomId
    );


    player->modifyHealth(
        hp -
        player->getHealth()
    );


    player->addSanity(
        sanity -
        player->getSanity()
    );


    player->clearInventory();


    for (const auto& item :
         loadedInventory)
    {
        player->addItemSilently(
            item
        );
    }


    // 清空房间物品。
    for (const auto& roomIdToClear :
         SAVE_ROOM_IDS)
    {
        auto roomIt =
            rooms.find(roomIdToClear);


        if (roomIt != rooms.end()) {
            roomIt->second->clearItems();
        }
    }


    // 恢复房间物品。
    for (const auto& roomData :
         loadedRooms)
    {
        auto roomIt =
            rooms.find(
                roomData.roomId
            );


        if (roomIt == rooms.end()) {
            continue;
        }


        for (const auto& item :
             roomData.items)
        {
            roomIt->second->addItemSilently(
                item
            );
        }
    }


    // 恢复门锁。
    for (const auto& lockData :
         loadedLocks)
    {
        auto roomIt =
            rooms.find(
                lockData.roomId
            );


        if (roomIt == rooms.end()) {
            continue;
        }


        for (const auto& direction :
             DIRECTIONS)
        {
            const auto lockIt =
                lockData.locks.find(
                    direction
                );


            if (lockIt !=
                lockData.locks.end())
            {
                roomIt->second->setExitLocked(
                    direction,
                    lockIt->second
                );
            }
        }
    }


    visitedRooms =
        std::move(
            loadedVisited
        );


    visitedRooms.insert(
        roomId
    );


    // ========================================================
    // 恢复调查状态
    // ========================================================

    auto cellIt =
        rooms.find("cell");


    if (cellIt != rooms.end()) {

        for (const auto& [
                 itemId,
                 aliases
             ] : itemInspectableLinks)
        {
            if (!cellIt->second->getItem(itemId)) {

                for (const auto& alias :
                     aliases)
                {
                    cellIt->second->updateInspectable(
                        alias,
                        "这里已经空空如也。"
                        "里面的物品已经被你拿走了。"
                    );
                }
            }
            else if (itemId == "iron_pipe") {

                addInspectableAliases(
                    *cellIt->second,
                    "床板已经腐朽。"
                    "裂缝中似乎藏着某件坚硬工具。",
                    {"木床", "bed"}
                );
            }
            else if (itemId == "matchbox") {

                addInspectableAliases(
                    *cellIt->second,
                    "枯草堆虽然潮湿，"
                    "里面似乎有一个防潮容器。",
                    {"枯草", "hay"}
                );
            }
        }
    }


    if (waterDrained) {

        auto wellIt =
            rooms.find("well");


        if (wellIt != rooms.end()) {
            addInspectableAliases(
                *wellIt->second,
                "水阀已经被打开。"
                "井底的黑水已经全部排空。",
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
                "密码盘已经启动。"
                "九个刻度中，四个位置等待正确顺序。",
                {"密码盘", "panel"}
            );


            addInspectableAliases(
                *clocktowerIt->second,
                "黄金齿轮已经安装。"
                "钟楼主轴正在正常运转。",
                {"主轴", "shaft", "gear_slot"}
            );
        }
    }


    if (altarOpened) {

        auto altarIt =
            rooms.find("altar");


        if (altarIt != rooms.end()) {
            addInspectableAliases(
                *altarIt->second,
                "圣坛中央的石台已经升起。"
                "钥匙和圣水曾经放置于此。",
                {"火盆", "brazier"}
            );
        }
    }


    if (isPurified) {

        auto altarIt =
            rooms.find("altar");


        if (altarIt != rooms.end()) {
            addInspectableAliases(
                *altarIt->second,
                "圣坛已经被彻底净化。"
                "空气中再也没有诅咒的痕迹。",
                {"火盆", "brazier"}
            );
        }
    }


    std::cout
        << "[读取] 游戏进度读取成功。\n";


    // 注意：
    // 读取存档后不自动显示地图。
    // 玩家需要输入 map / m。
    const auto currentRoomIt =
        rooms.find(
            player->getCurrentRoomId()
        );


    if (currentRoomIt != rooms.end()) {
        currentRoomIt->second->displayRoomInfo();
    }
}


// ============================================================
// 地图
// ============================================================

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
    constexpr int colWidth =
        cellWidth + 2;


    std::cout
        << "\n[地图]\n";


    std::cout
        << std::string(
            (maxX - minX + 1) *
            (colWidth + 1) / 2,
            ' '
        )
        << "N\n";


    std::cout
        << "+";


    for (int x = minX;
         x <= maxX;
         ++x)
    {
        std::cout
            << std::string(
                colWidth,
                '-'
            )
            << "+";
    }


    std::cout << "\n";


    for (int y = minY;
         y <= maxY;
         ++y)
    {
        std::cout << "|";


        for (int x = minX;
             x <= maxX;
             ++x)
        {
            std::string roomId;


            for (const auto& [
                     id,
                     coordinate
                 ] : coords)
            {
                if (coordinate.first == x &&
                    coordinate.second == y &&
                    visitedRooms.count(id))
                {
                    roomId = id;
                    break;
                }
            }


            if (roomId.empty()) {
                std::cout
                    << std::string(
                        colWidth,
                        ' '
                    )
                    << "|";
                continue;
            }


            const auto roomIt =
                rooms.find(roomId);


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
                display =
                    "▶" +
                    display;
            }


            const int width =
                displayWidth(display);


            if (width >= colWidth) {
                std::cout
                    << display.substr(
                        0,
                        static_cast<
                            std::size_t>(
                            colWidth
                        )
                    )
                    << "|";
                continue;
            }


            const int leftPad =
                (colWidth - width) / 2;


            const int rightPad =
                colWidth -
                width -
                leftPad;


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
        }


        std::cout
            << "\n";


        std::cout
            << "+";


        for (int x = minX;
             x <= maxX;
             ++x)
        {
            std::cout
                << std::string(
                    colWidth,
                    '-'
                )
                << "+";
        }


        std::cout
            << "\n";
    }


    std::cout
        << std::string(
            (maxX - minX + 1) *
            (colWidth + 1) / 2,
            ' '
        )
        << "S\n";
}


// ============================================================
// 清屏
// ============================================================

void Game::clearScreen() const {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}