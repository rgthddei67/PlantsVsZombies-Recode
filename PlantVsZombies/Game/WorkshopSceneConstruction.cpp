#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "Board/Board.h"
#include "Plant/Plant.h"
#include "../GameApp.h"
#include "../UI/GameMessageBox.h"
#include "../Reanimation/Animator.h"
#include <algorithm>
#include <format>

namespace {
using namespace Workshop;
using M = Machine;
const glm::vec4 ink{65,51,36,255}, leaf{47,100,63,255}, rust{159,60,36,255}; // 正文、可施工与警告色
const glm::vec4 cream{255,248,220,255}, paper{244,232,188,255}, frame{107,75,45,255}; // 便签、纸面与画框色
const glm::vec4 gold{255,224,133,255}, sage{218,226,183,255}; // 按钮文字与当前方案底色
const glm::vec4 otherPage{121,203,187,255}; // 未满级分布图中其他页的机器，与本页金色区分
void Note(const std::string& text, float x, float y, int size = 16, glm::vec4 color = ink) {
    GameAPP::GetInstance().DrawText(text, Vector(x,y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
void Box(Graphics* g, float x, float y, float w, float h, glm::vec4 color) {
    constexpr float r = 8; // 纸卡圆角半径，逻辑像素
    g->FillRect(x+r,y,w-2*r,h,color);
    g->FillRect(x,y+r,w,h-2*r,color);
    for (float dx : {r,w-r}) for (float dy : {r,h-r}) g->FillCircle(x+dx,y+dy,r,color);
}
void Rule(Graphics* g, float y) {
    for (int i=0; i<58; ++i) g->FillRect(400 + i*10.f,y,6,1,glm::vec4(161,141,99,200));
}
}

void WorkshopScene::CloseDesk() {
    if (mDesk) mDesk->Close();
    mDesk.reset(); mDeskControls.clear(); mDeskDave.reset(); mLayoutPreviews = {};
    mDeskNotice.clear(); mOverwriteSlot = -1; mUnfinishedMachines.clear();
}

void WorkshopScene::CompleteArea(int first, int last) {
    mAreaFirst = first; mAreaLast = last;
    CancelTool();
    OpenDesk(Desk::Work);
}

void WorkshopScene::SetConstructionTool(Tool mode) {
    CloseDesk(); CancelTool(); SetFrontView(false); mTool = mode;
    if (mode == Tool::Region) mNotice = "拖出选框或点两个对角格。点两次同一格可单选，查看可取消。";
    if (mode == Tool::PickBox) mNotice = "请点目标配电箱。选区内的用电机器将切换到这条支路。";
    if (mode == Tool::Paste) mNotice = "只复制机器设置和区域内连线。库存、在制品和计时不会复制。";
    if (mode == Tool::ReturnAmmo) mNotice = "点目标弹药仓。装不下的部分会留在原路。";
}

/** 所有选区操作只在落点提交后写盘，复制预览与取消均不消耗阳光。 */
bool WorkshopScene::ConstructionClick(int index) {
    if (mTool == Tool::Paste) {
        const auto quote = World().PasteQuote(mClipboard,index);
        if (!quote.Ready()) ShowError(quote.error,"施工条件还没满足");
        else if (World().Paste(mClipboard,index)) {
            mNotice = std::format("建好 {} 台，花了 {} 阳光。还可以接着放。",quote.count,quote.cost);
            SaveBase();
        } else ShowError("施工图的端口或水管无法连接，未扣阳光。");
        return true;
    }
    if (mTool == Tool::PickBox) {
        const auto q = World().BatchQuote(mAreaFirst,mAreaLast,Batch::Connect,index);
        if (!q.Ready()) ShowError(q.error);
        else if (World().ApplyBatch(mAreaFirst,mAreaLast,Batch::Connect,index)) {
            CancelTool(); mNotice = std::format("已为 {} 台机器接电。",q.count); SaveBase();
        }
        return true;
    }
    if (mTool == Tool::ReturnAmmo) {
        const int moved = World().ReturnAmmo(mReturnRow,mReturnItem,index,true);
        if (moved == 0) ShowError("请选择还有空位、收这种物料的弹药仓。仅准备期能退料。");
        else {
            CancelTool(); mNotice = std::format("已退回 {} 份{}，第 {} 路还剩 {} 份。",moved,AmmoName(static_cast<int>(mReturnItem)),
                mReturnRow+1,World().Lanes()[mReturnRow].Inventory(mReturnItem)); SaveBase();
        }
        return true;
    }
    return false;
}

void WorkshopScene::SelectLayoutSlot(int slot) {
    auto& app = GameAPP::GetInstance();
    auto& library = app.mWorkshopLayouts;
    if (slot < 0 || slot >= LayoutSlots) return;
    const bool used = slot < static_cast<int>(library.size()) && !library[slot].is_null();
    if (mDeskPage == Desk::Library) {
        if (!used) { mDeskNotice = "这个夹子还是空的。先框选一段生产线，再存入方案库。"; return; }
        mClipboard = mLayoutPreviews[slot].plan;
        if (mClipboard.parts.empty()) { mDeskNotice = "图纸不完整，请重新保存。"; return; }
        SetConstructionTool(Tool::Paste); return;
    }
    if (used && mOverwriteSlot != slot) {
        mOverwriteSlot = slot;
        mDeskNotice = std::format("第 {} 份图纸已使用。再点一次该槽位，才会覆盖旧图纸。",slot+1);
        return;
    }
    auto plan = World().CaptureLayout(mAreaFirst,mAreaLast);
    if (plan.parts.empty()) { mDeskNotice = "圈到的全是空地，请重新框选。"; return; }
    const auto previous = library;
    library[slot] = plan.Save();
    if (!app.mGameInfoSaver.SavePlayerInfo()) {
        library = previous; mDeskNotice = "玩家存档写入失败，原方案已保留。"; return;
    }
    OpenDesk(Desk::Work);
    mDeskNotice = std::format("收进第 {} 个图纸夹了！重建基地也能用。",slot+1);
}

void WorkshopScene::DeskAction(const std::string& action) {
    if (action == "desk_close") { CloseDesk(); return; }
    if (action == "desk_back") { OpenDesk(Desk::Work); return; }
    if (action == "desk_unfinished") { OpenDesk(Desk::Unfinished); return; }
    if (action == "desk_all") { OpenDesk(Desk::Work,true); return; }
    if (action == "desk_region") { SetConstructionTool(Tool::Region); return; }
    if (action == "desk_box") { SetConstructionTool(Tool::PickBox); return; }
    if (action == "desk_store") { OpenDesk(Desk::StoreLayout); return; }
    if (action == "desk_library") { OpenDesk(Desk::Library); return; }
    if (action == "desk_remove") { OpenDesk(Desk::Remove); return; }
    if (action == "desk_copy") {
        mClipboard = World().CaptureLayout(mAreaFirst,mAreaLast);
        if (mClipboard.parts.empty()) mDeskNotice = "空地可没法复制，先框几台机器吧！";
        else SetConstructionTool(Tool::Paste);
        return;
    }
    if (action == "desk_single" || action == "desk_max") {
        mUpgradeChoice = action == "desk_single" ? Batch::Upgrade : Batch::Maximize;
        mDeskNotice.clear(); return;
    }
    if (action == "desk_passive" || action == "desk_wired") {
        auto* plant = SelectedFrontPlant();
        const auto choice = action == "desk_passive" ? Retrofit::Passive : Retrofit::Wired;
        if (!plant || !mBoard->RetrofitWorkshopPlant(plant->mPlantID,choice)) {
            mDeskNotice = "只在准备期换装。请检查余额，已经装好的分支不用再买。"; return;
        }
        if (mDeskDave) mDeskDave->PlayTrack("anim_smalltalk",1,0);
        SaveBase(); mDeskNotice = choice == Retrofit::Passive ? "装好了！这套会一直生效。" : "接下来，在工厂造个改装控制器，指定这株植物。";
        return;
    }
    const auto batch = action == "desk_scrap" ? Batch::Remove : action == "desk_on" ? Batch::Start
        : action == "desk_off" ? Batch::Stop : mUpgradeChoice;
    const auto q = World().BatchQuote(mAreaFirst,mAreaLast,batch);
    if (!q.Ready()) { mDeskNotice = q.error; return; }
    if (!World().ApplyBatch(mAreaFirst,mAreaLast,batch)) { mDeskNotice = "我得重新算一下，刚才没动你的机器。"; return; }
    SaveBase();
    if (batch == Batch::Remove) {
        CloseDesk(); CancelTool(); mNotice = std::format("已拆除 {} 台，返还 {} 阳光。",q.count,-q.cost); return;
    }
    if (mDeskDave) mDeskDave->PlayTrack("anim_mediumtalk",1,0);
    mDeskNotice = q.cost ? std::format("搞定！{} 台升级完毕，一共花了 {} 阳光。",q.count,q.cost)
        : std::format("已{} {} 台，跳过 {} 台。",batch == Batch::Start ? "开启" : "关闭",q.count,q.skipped);
}

/** 建造、方案库、退料与改装共用一套可暂停的工作台；切页销毁上一页的命中区。 */
void WorkshopScene::OpenDesk(Desk page, bool whole) {
    CloseDesk();
    if (mLoadFailed || World().State() == Phase::Dead) return;
    CancelMapGesture(); ClearFrontPreview(); mTooltipLines.clear(); mHoverKey = -1;
    if (whole) {
        CancelTool(); mAreaFirst = 0; mAreaLast = FactoryIndex(World().FactoryRows()-1,World().Columns()-1);
        mUpgradeChoice = Batch::Maximize;
    }
    mDeskPage = page;
    auto builder = GameMessageBox::Builder(Vector(550,300)).Panel(1000,550);
    std::vector<std::string> keys;
    auto add = [&](std::string key, const std::string& label, int x, int y, int w, int h = 38, int font = 16,
                   std::function<void()> callback = {}) {
        keys.push_back(key);
        if (!callback) callback = [this,key] { DeskAction(key); };
        builder.Button(label,Vector(x,y),Vector(w,h),font,std::move(callback),ResourceKeys::Textures::IMAGE_BUTTONSMALL,false);
    };
    if (page == Desk::Unfinished) add("desk_back","返回清单",882,47,137,35);
    else add("desk_close","返回",925,47,94,35);
    if (page == Desk::Work) {
        add("desk_region","重新框选",87,350,120);
        add("desk_all","选择全厂",217,350,120);
        add("desk_copy","复制区域",87,397,120);
        add("desk_box","批量接电",217,397,120);
        add("desk_on","批量开启",87,444,120);
        add("desk_off","批量关闭",217,444,120);
        add("desk_remove","拆除选区…",87,494,250,36);
        add("desk_unfinished","查看未满级",838,111,157,38);
        add("desk_single","只升一级",408,170,171,40);
        add("desk_max","升至最高",596,170,171,40);
        add("desk_upgrade","确认升级",789,336,189,49,20);
        add("desk_store","存入方案库",408,445,195,40);
        add("desk_library","打开方案库",619,445,195,40);
    } else if (page == Desk::Unfinished) {
        // 报价只包含当前能升的机器。明细按最终等级筛选，未解锁和缺阳光的也保留。
        for (int i : World().SelectedMachines(mAreaFirst,mAreaLast)) {
            const auto& c = World().Cells()[i];
            if (CanUpgradeMachine(c.type) && c.level < MaxUpgradeLevel) mUnfinishedMachines.push_back(i);
        }
        for (int row=0; row<kUpgradeRows; ++row)
            add("desk_locate_"+std::to_string(row),"定位",894,151+row*49,100,36,16,[this,row] { FocusUpgradeMachine(row); });
        add("desk_prev","上一页",727,451,125,38,16,[this] { SetUpgradePage(mUpgradePage-1); });
        add("desk_next","下一页",866,451,125,38,16,[this] { SetUpgradePage(mUpgradePage+1); });
    } else if (page == Desk::Library || page == Desk::StoreLayout) {
        const auto& saved = GameAPP::GetInstance().mWorkshopLayouts;
        for (int slot = 0; slot < LayoutSlots; ++slot) {
            if (slot < static_cast<int>(saved.size()) && !saved[slot].is_null()) {
                auto& preview = mLayoutPreviews[slot];
                preview.plan = Layout::Read(saved[slot]);
                preview.quote = World().LayoutQuote(preview.plan);
            }
            add("desk_slot_"+std::to_string(slot),page == Desk::Library ? "使用" : "存入",
                392+(slot%2)*326+203,143+slot/2*78,88,35,14,[this,slot] { SelectLayoutSlot(slot); });
        }
        add("desk_back","返回施工单",126,464,179);
    } else if (page == Desk::Remove) {
        add("desk_back","我再想想",423,390,203,44);
        add("desk_scrap","确认拆除",732,390,203,44);
    } else if (page == Desk::Retrofit) {
        add("desk_passive","安装常规改装",426,358,219,44);
        add("desk_wired","安装电控改装",744,358,219,44);
    } else {
        for (int a=0; a<AmmoCount; ++a) add("desk_ammo_"+std::to_string(a),"选择仓库",800,136+a*54,154,36,15,[this,a] {
            mReturnItem = static_cast<Ammo>(a);
            if (World().State() != Phase::Planning || !World().Lanes()[mReturnRow].Inventory(mReturnItem)) {
                mDeskNotice = "只在准备期退料，先挑一种有库存的物料。"; return;
            }
            SetConstructionTool(Tool::ReturnAmmo);
        });
    }
    auto reanim = ResourceManager::GetInstance().GetReanimation(ResourceKeys::Reanimations::REANIM_CRAZY_DAVE);
    mDeskDave = std::make_shared<Animator>(std::move(reanim));
    mDeskDave->PlayTrack("anim_smalltalk",1,0);
    mDesk = builder.Show();
    for (size_t i=0;i<keys.size();++i) {
        auto button=mDesk->GetButton(i);
        button->SetTextColor(keys[i]=="desk_scrap" || keys[i]=="desk_remove" ? glm::vec4(255,183,151,255) : gold);
        button->SetHoverTextColor(cream);
        mDeskControls.emplace(keys[i],button);
    }
    if (page == Desk::Unfinished) SetUpgradePage(0);
    mDesk->SetCustomDraw([this](Graphics* g) { DrawDesk(g); });
}

/** 翻页只更新当前页命中区，末页空行不能选中上一页的机器。 */
void WorkshopScene::SetUpgradePage(int page) {
    const int count = static_cast<int>(mUnfinishedMachines.size());
    const int last = std::max(0,count-1)/kUpgradeRows;
    mUpgradePage = std::clamp(page,0,last);
    mDeskControls.at("desk_prev")->SetEnabled(mUpgradePage > 0);
    mDeskControls.at("desk_next")->SetEnabled(mUpgradePage < last);
    for (int row=0; row<kUpgradeRows; ++row)
        mDeskControls.at("desk_locate_"+std::to_string(row))->SetEnabled(mUpgradePage*kUpgradeRows+row < count);
}

/** 从清单回到查看模式，放大到至少原尺寸并居中选中，不执行升级。 */
void WorkshopScene::FocusUpgradeMachine(int row) {
    const int slot = mUpgradePage*kUpgradeRows + row;
    if (slot < 0 || slot >= static_cast<int>(mUnfinishedMachines.size())) return;
    const int index = mUnfinishedMachines[slot];
    CloseDesk(); CancelTool();
    Act("select_machine",index);
    const int r = FactoryRow(index), col = FactoryColumn(index);
    const auto anchor = CellScreenCenter(r,col);
    ZoomFactory(std::max(1.f,mMapZoom),anchor,Vector(kGridX+kViewW/2,kGridY+kViewH/2)-anchor);
    mNotice = std::format("已选中第 {} 行第 {} 列的{}，双击可查看升级。",r+1,col+1,Describe(World().Cells()[index].type).name);
}

/** 清单按工厂行列排序，左侧缩略图以全厂为参照，亮色标出本页位置。 */
void WorkshopScene::DrawUpgradeList(Graphics* g) {
    const int count = static_cast<int>(mUnfinishedMachines.size());
    const int first = mUpgradePage*kUpgradeRows;
    if (!count) {
        Note("查完啦，没有漏升的机器！",550,254,24,leaf);
        Note("只统计有升级选项的设备。",596,303,17,frame);
        return;
    }
    const auto& world = World();
    const float step = 156.f / std::max(world.Columns(),world.FactoryRows());
    const float x = 212 - world.Columns()*step*.5f, y = 421 - world.FactoryRows()*step*.5f;
    Box(g,85,338,254,168,leaf);
    for (int r=0; r<world.FactoryRows(); ++r)
        for (int col=0; col<world.Columns(); ++col)
            g->FillRect(x+col*step,y+r*step,step-1,step-1,glm::vec4(71,124,81,255));
    for (int i=0; i<count; ++i) {
        const int index = mUnfinishedMachines[i];
        const bool here = first <= i && i < first+kUpgradeRows;
        g->FillRect(x+FactoryColumn(index)*step,y+FactoryRow(index)*step,step-1,step-1,here ? gold : otherPage);
    }
    Note("黄色标出本页机器",148,514,15,leaf);
    Note("机器",435,116,17,leaf); Note("工厂位置",573,116,17,leaf);
    Note("当前等级",696,116,17,leaf); Note("升一级",798,116,17,leaf);
    for (int row=0; row<kUpgradeRows && first+row<count; ++row) {
        const int index = mUnfinishedMachines[first+row];
        const auto& c = world.Cells()[index];
        const auto& def = Describe(c.type);
        const float top = 146+row*49.f;
        const bool hover = mDeskControls.at("desk_locate_"+std::to_string(row))->IsHovered();
        if (hover) g->DrawRect(x+FactoryColumn(index)*step,y+FactoryRow(index)*step,step-1,step-1,ink);
        if (hover || !(row%2)) Box(g,384,top,626,46,hover ? sage : paper);
        DrawMachineImage(g,c.type,394,top+5,.65f,c.direction);
        Note(def.name,435,top+12,17);
        Note(std::format("{} 行 {} 列",FactoryRow(index)+1,FactoryColumn(index)+1),573,top+12,17);
        Note(std::format("Lv.{} / {}",c.level,MaxUpgradeLevel),699,top+12,17);
        const int wave = UpgradeWaves[c.level], cost = UpgradeCost(def.cost,c.level);
        if (world.CompletedWaves() < wave) Note(std::format("守住第 {} 波",wave),787,top+13,15,frame);
        else Note(std::format("{} 阳光",cost),798,top+12,17,world.CanBuyUpgrade(def.cost,c.level) ? leaf : rust);
    }
    Note(std::format("共 {} 台     第 {} / {} 页",count,mUpgradePage+1,(count+kUpgradeRows-1)/kUpgradeRows),401,459,18,leaf);
}

/** 施工单用同一份报价绘制余额、跳过数和戴夫的提示，按钮回调仍会重新核价。 */
void WorkshopScene::DrawDesk(Graphics* g) {
    const auto page = mDeskPage;
    const bool work = page == Desk::Work, library = page == Desk::Library || page == Desk::StoreLayout;
    const auto q = (work || page == Desk::Remove)
        ? World().BatchQuote(mAreaFirst,mAreaLast,work ? mUpgradeChoice : Batch::Remove) : Quote{};
    const int left = std::min(FactoryColumn(mAreaFirst),FactoryColumn(mAreaLast));
    const int top = std::min(FactoryRow(mAreaFirst),FactoryRow(mAreaLast));
    const int width = std::abs(FactoryColumn(mAreaFirst) - FactoryColumn(mAreaLast)) + 1;
    const int height = std::abs(FactoryRow(mAreaFirst) - FactoryRow(mAreaLast)) + 1;
    const bool whole = width == World().Columns() && height == World().FactoryRows();
    const auto scope = whole ? "全厂" : std::format("第 {} 行 {} 列起",top+1,left+1);
    const auto balance = World().Energy();
    const char* title = work ? "区域施工" : page == Desk::Unfinished ? "未满级机器" : library ? (page == Desk::Library ? "方案库" : "收好施工图")
        : page == Desk::Remove ? "拆除确认" : page == Desk::Retrofit ? "植物改装" : "前线退料";
    std::string hello = "把生产线装进口袋！", advice = "重开基地，图纸还在。";
    if (work) {
        if (!q.count) {
            hello = q.skipped ? "扳手也能歇会儿了！" : "这儿还空着呢！";
            advice = q.skipped ? "能升的都到当前上限啦。" : "打开方案库试试吧。";
        } else if (!q.Ready()) { hello = "先把阳光攒一攒。"; advice = q.error + "，也可以缩小选区。"; }
        else { hello = std::format("这 {} 台交给我！",q.count); advice = "你点头，我才开工。"; }
    } else if (page == Desk::Unfinished) {
        hello = mUnfinishedMachines.empty() ? "扳手可以歇会儿啦！" : std::format("还有 {} 台没升满！",mUnfinishedMachines.size());
        advice = whole ? "查的是整个工厂。" : std::format("选区从 {} 行 {} 列起，共 {} × {} 格。",top+1,left+1,width,height);
    } else if (page == Desk::Remove) {
        hello = "扳手先放一放……"; advice = "仓里的东西也要丢掉哦！";
    } else if (page == Desk::Retrofit) {
        hello = "想给谁加点本事？"; advice = "换一套也要再花阳光哦。";
    } else if (page == Desk::ReturnAmmo) {
        hello = "弹仓快挤爆了？"; advice = "仓库放不下的，我留在原路。";
    }
    g->FillRect(0,0,SCENE_WIDTH,SCENE_HEIGHT,glm::vec4(17,25,18,168));
    Box(g,55,31,1000,550,glm::vec4(24,19,10,125));
    Box(g,50,25,1000,550,frame); Box(g,56,31,988,538,paper);
    Box(g,70,41,960,48,leaf);
    Note("戴夫的工坊",89,52,22,cream); Note("/",238,51,23,sage); Note(title,270,50,24,gold);
    Note("可用阳光  " + CompactSun(balance),655,55,18,cream);
    Box(g,72,101,280,445,sage); Box(g,367,101,660,445,cream);
    Box(g,85,113,254,141,leaf);
    g->PushClipRect(85,113,254,141);
    const auto* garden = ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_BACKGROUND_WORKSHOP_GARDEN,false);
    g->DrawTexture(garden,74,87,280,231);
    g->FillRect(85,113,254,141,glm::vec4(44,74,35,84));
    if (mDeskDave) mDeskDave->Draw(g,170,86,.37f);
    g->PopClipRect();
    g->FillCircle(262,223,4,cream); g->FillCircle(270,236,7,cream); g->FillCircle(277,250,11,cream);
    Box(g,85,247,254,84,cream);
    Note(hello,100,257,20,leaf);
    Note(advice,100,294,g->MeasureTextWidth(advice,ResourceKeys::Fonts::FONT_FZCQ,15)>224 ? 12 : 15);
    std::string hint;
    if (work) {
        Note("升级清单",404,119,23,leaf);
        Note(std::format("{}  ·  {} × {} 格  ·  {} 台",scope,width,height,q.count+q.skipped),529,124,16);
        Box(g,mUpgradeChoice == Batch::Upgrade ? 404 : 592,166,179,48,leaf);
        Note(std::format("当前上限   Lv.{}",World().CompletedWaves() >= UpgradeWaves[2] ? 3
            : World().CompletedWaves() >= UpgradeWaves[1] ? 2 : 1),809,181,16,leaf);
        Box(g,404,229,575,79,paper);
        for (int i=0; i<3; ++i) {
            const float x = 432.f+i*186;
            if (i) g->FillRect(x-28,242,1,53,frame);
            Note(i == 0 ? "待升级" : i == 1 ? "自动跳过" : "合计阳光",x,237,15);
            Note(i == 0 ? std::format("{} 台",q.count) : i == 1 ? std::format("{} 台",q.skipped) : std::to_string(q.cost),
                x,262,24,i == 2 && q.cost > balance ? rust : leaf);
        }
        Note(q.Ready() ? "升级后还剩  " + CompactSun(balance-q.cost) + " 阳光" :
            q.count ? q.error : "选区内暂无可升的机器",410,330,20,q.Ready() ? leaf : rust);
        Note("跳过已达当前上限和不支持升级的机器。",410,367,15);
        Rule(g,405);
        Note("模块图纸",407,415,18,leaf);
        Note("保留等级、设置与内部连线，库存和生产进度从零开始。",510,418,15);
        Note("跟随玩家存档",839,456,16,leaf);
        hint = "拖动框选，或依次点两个对角格。跨格机器按整台计算。";
    } else if (page == Desk::Unfinished) {
        DrawUpgradeList(g);
        if (mUnfinishedMachines.empty()) hint = whole ? "新建机器后，可以再来这里检查。" : "返回清单，点「选择全厂」检查其他区域。";
        else hint = "红色价格表示阳光不足。点「定位」回到工厂，只选中机器，不花阳光。";
    } else if (library) {
        Note("图纸会跟着你走。开工前仍要解锁机器、蓝图并付清造价。",397,109,16,leaf);
        int preview = -1;
        for (int i=0;i<LayoutSlots;++i) {
            const float x = 380+(i%2)*326.f, y = 135+(i/2)*78.f;
            const auto& [plan,quote] = mLayoutPreviews[i];
            Box(g,x,y,309,67,mOverwriteSlot == i ? gold : paper);
            Note(std::format("{:02}",i+1),x+9,y+17,19,leaf);
            if (plan.parts.empty()) Note("空图纸夹",x+46,y+17,17,frame);
            else {
                Note(std::format("{} × {} 格  ·  {} 台",plan.width,plan.height,plan.parts.size()),x+45,y+6,15);
                Note(std::format("{} 阳光",quote.cost),x+45,y+34,15,quote.Ready() ? leaf : rust);
                if (preview < 0 || mDeskControls.at("desk_slot_"+std::to_string(i))->IsHovered()) preview = i;
                DrawMachineImage(g,plan.parts.front().config.type,x+169,y+23,.57f,plan.parts.front().config.direction);
            }
        }
        hint = page == Desk::StoreLayout ? "选一个图纸夹。已有方案的槽位需要再点一次才会覆盖。" : "选择图纸后，点厂区空地放置。按右键或点查看取消。";
        if (preview < 0) {
            Note("随玩家保存",110,360,21,leaf); Note("八个图纸夹，随时换新。",100,399,16);
        } else {
            const auto& [plan,quote] = mLayoutPreviews[preview];
            Note(std::format("第 {} 份  ·  {}",preview+1,quote.Ready() ? "可以施工" : "暂时不能施工"),97,338,17,quote.Ready() ? leaf : rust);
            if (!quote.Ready() && page == Desk::Library) hint = std::format("第 {} 份图纸  ·  {}",preview+1,quote.error);
            // 小型模块显示真实机器。大型工厂以等比例色块呈现占地，避免缩成模糊文字。
            Box(g,86,368,252,86,leaf);
            const float step = std::min({34.f,232.f/plan.width,76.f/plan.height});
            const float ox = 212 - step*plan.width*.5f, oy = 411 - step*plan.height*.5f;
            for (const auto& p : plan.parts) {
                const auto type = p.config.type;
                const float x = ox + FactoryColumn(p.offset) * step, y = oy + FactoryRow(p.offset) * step;
                if (step >= 20.f) DrawMachineImage(g,type,x,y,step / (type == M::Reactor ? 31.f : 56.f),p.config.direction);
                else {
                    const auto color = IsPowerFacility(type) || type == M::PowerBox ? gold
                        : IsLogic(type) || IsSupport(type) ? glm::vec4(121,220,236,255) : cream;
                    g->FillRect(x,y,step*(type == M::Reactor ? 2 : 1)-.8f,step-.8f,color);
                }
            }
        }
    } else if (page == Desk::Remove) {
        DrawMachineImage(g,M::Store,166,358,1.7f);
        Note("拆除前先转移库存",128,466,18,rust);
        Note(std::format("即将拆除 {} 台机器",q.count),410,139,26,rust);
        Note(std::format("{}   ·   {} × {} 格",scope,width,height),410,189,19);
        Rule(g,228);
        Note(std::format("返还 {} 阳光", -q.cost),410,248,23,leaf);
        Note(std::format("丢弃库存与预留物料 {} 份，移除相关连线。",q.cargo),410,295,19,rust);
        Note("在制品和生产进度会丢失。重建同类支援设备会接续冷却。",410,332,17);
        hint = q.Ready() ? "只想停产一阵？回到施工单，点「批量关闭」即可。" : q.error;
    } else if (page == Desk::Retrofit) {
        const auto* plant = SelectedFrontPlant();
        if (plant) {
            const auto* info = FindPlant(plant->mPlantType);
            const std::string key = plant->mPlantType == PlantType::PLANT_DEEPWINTERMELON ? "wintermelon" : info->key;
            Note(std::string(info->name)+"  ·  选一种改装",399,122,22,leaf);
            Note(std::format("每次 {} 阳光",RetrofitCost),809,128,17);
            DrawPlantPicture(g,plant->mPlantType,115,350,190,156);
            for (int i=0;i<2;++i) {
                const float x = 387+i*318.f;
                const bool installed = plant->GetRetrofit() == (i ? Retrofit::Wired : Retrofit::Passive);
                const auto prefix = "retrofit."+key+(i ? ".wired." : ".passive.");
                Box(g,x,174,299,248,installed ? sage : paper);
                Note(i ? "电控型" : "常规型",x+22,191,18,leaf);
                if (installed) Note("已安装",x+209,193,16,rust);
                Note(Workshop::Text(prefix+"name"),x+22,232,24);
                Note(Workshop::Text(prefix+"effect"),x+22,280,16);
                Note(i ? "需要改装控制器" : "常驻生效",x+22,315,15,leaf);
            }
            Note(std::format("控制器每次耗电 {:.2f} kWh，每株冷却 {:.0f} 秒。",ControlKwh,ControlCooldown),404,439,16);
            Note("在工厂指定前线植物，接入 A 口信号即可自动触发。",404,469,16);
            hint = World().State() == Phase::Planning ? "仅准备期可购买或换装，植物阵亡后需要重新培养。" : "袭击中只能查看，准备期再来换装吧。";
        }
    } else {
        const auto& lane = World().Lanes()[mReturnRow];
        DrawMachineImage(g,M::Store,166,358,1.7f);
        Note(std::format("第 {} 路  ·  库存 {} / {}",mReturnRow+1,lane.TotalStock(),MagazineCapacity),123,458,17,leaf);
        Note("退料不改变配额",144,491,16);
        Note(std::format("第 {} 路",mReturnRow+1),412,108,17,leaf);
        Note("现存 / 配额",617,108,16,leaf);
        for (int a=0; a<AmmoCount; ++a) {
            const auto item = static_cast<Ammo>(a);
            const float y = 132 + a*54.f;
            if (!(a%2)) Box(g,391,y,607,46,paper);
            DrawItemIcon(g,item,412,y+7,33);
            Note(AmmoName(a),463,y+12,17);
            Note(std::format("{} / {}",lane.Inventory(item),lane.Quota(item)),624,y+10,19,lane.Inventory(item) ? leaf : frame);
        }
        Note("退料回填不重复计入配送委托。调低配额可避免自动回填。",404,470,16,rust);
        hint = "准备期点「选择仓库」，再点工厂里接收这种物料的弹药仓。";
    }
    Rule(g,499);
    const auto& line = mDeskNotice.empty() ? hint : mDeskNotice;
    Note(line,400,511,g->MeasureTextWidth(line,ResourceKeys::Fonts::FONT_FZCQ,16)>594 ? 14 : 16,mDeskNotice.empty() ? frame : leaf);
    for (const auto& [key,button] : mDeskControls) {
        if (page == Desk::Unfinished && !button->IsEnabled()) continue;
        bool dim = (key == "desk_upgrade" || key == "desk_scrap") && !q.Ready();
        if (page == Desk::ReturnAmmo && key.starts_with("desk_ammo_"))
            dim = World().State() != Phase::Planning || !World().Lanes()[mReturnRow].Inventory(static_cast<Ammo>(key.back()-'0'));
        if (page == Desk::Library && key.starts_with("desk_slot_")) {
            const auto& slots = GameAPP::GetInstance().mWorkshopLayouts;
            const size_t slot = key.back()-'0';
            dim = slot >= slots.size() || slots[slot].is_null();
        }
        if (page == Desk::Retrofit && (key == "desk_passive" || key == "desk_wired")) {
            const auto* p = SelectedFrontPlant();
            dim = !p || p->GetRetrofit() == (key == "desk_passive" ? Retrofit::Passive : Retrofit::Wired)
                || World().State() != Phase::Planning || balance < RetrofitCost;
        }
        if (dim) button->SetTextColor(glm::vec4(189,190,181,255));
        else button->SetTextColor(key == "desk_scrap" || key == "desk_remove" ? glm::vec4(255,183,151,255) : gold);
        button->Draw(g);
    }
}

/** 预览使用落点实际报价，缩放与工厂相机一致；不在格内操作时不覆盖信息栏。 */
void WorkshopScene::DrawArea(Graphics* g) {
    if ((mTool != Tool::Region && mTool != Tool::Paste && mTool != Tool::ReturnAmmo && mTool != Tool::PickBox)
        || mUIManager.GetTopActiveMessageBox()) return;
    const int hover = FactoryCellAt(WorkshopPointer());
    const int anchor = mRegionStart >= 0 ? mRegionStart : mPressCell;
    if (hover < 0 && (mTool != Tool::Region || anchor < 0)) return;
    const float w = kCellW*mMapZoom, h = kCellH*mMapZoom;
    int first = hover, last = hover;
    std::string label;
    bool valid = true;
    if (mTool == Tool::Region) {
        first = anchor >= 0 ? anchor : hover;
        if (last < 0) last = first;
        label = std::format("选中 {} 台",World().SelectedMachines(first,last).size());
    } else if (mTool == Tool::Paste) {
        const auto q = World().PasteQuote(mClipboard,hover);
        valid = q.Ready();
        label = std::format("{} 台  ·  {} 阳光",q.count,q.cost);
        if (!valid) label += "  ·  " + q.error;
    } else if (mTool == Tool::PickBox) {
        const auto q = World().BatchQuote(mAreaFirst,mAreaLast,Batch::Connect,hover);
        valid = q.Ready(); label = valid ? std::format("接入 {} 台机器",q.count) : q.error;
    } else {
        const int count = World().ReturnAmmo(mReturnRow,mReturnItem,hover,false);
        valid = count > 0; label = valid ? std::format("退回 {} 份{}",count,AmmoName(static_cast<int>(mReturnItem))) : "请选择能接收的弹药仓";
    }
    const int row = std::min(FactoryRow(first),FactoryRow(last)), col = std::min(FactoryColumn(first),FactoryColumn(last));
    const float width = w*(mTool == Tool::Paste ? mClipboard.width : std::abs(FactoryColumn(first)-FactoryColumn(last))+1);
    const float height = h*(mTool == Tool::Paste ? mClipboard.height : std::abs(FactoryRow(first)-FactoryRow(last))+1);
    const auto pos = CellScreenCenter(row,col);
    const float x = pos.x - w*.5f, y = pos.y - h*.5f;
    const auto color = valid ? glm::vec4(113,254,174,255) : glm::vec4(255,126,98,255);
    g->PushClipRect(kGridX,kGridY,kViewW,kViewH);
    if (mTool == Tool::Paste) for (const auto& [offset,c,pumps] : mClipboard.parts) {
        const float px = x + (FactoryColumn(offset))*w, py = y + (FactoryRow(offset))*h;
        if (px >= kGridX+kViewW || py >= kGridY+kViewH || px+w*2 < kGridX || py+h < kGridY) continue;
        DrawMachineImage(g,c.type,px+w*.1f,py+h*.1f,mMapZoom*(c.type == M::Reactor ? 1.8f : 1.f),c.direction);
    }
    auto tint = color; tint.a = 48;
    g->FillRect(x,y,width,height,tint);
    for (float d : {0.f,1.f,2.f}) g->DrawRect(x+d,y+d,width-2*d,height-2*d,color);
    const auto size = g->MeasureTextWidth(label,ResourceKeys::Fonts::FONT_FZCQ,16)+28;
    // 默认靠左，框选左上或把生产线贴在左边时避开第一格。
    const bool overlap = y < kGridY+42 && x < kGridX+size+8;
    const float tagX = overlap ? kGridX+kViewW-size-8 : kGridX+8;
    const float tagY = overlap && x+width > tagX && y+height < kGridY+kViewH-44 ? kGridY+kViewH-41 : kGridY+7;
    Box(g,tagX,tagY,size,33,valid ? leaf : rust);
    Note(label,tagX+14,tagY+5,16,cream);
    g->PopClipRect();
}
