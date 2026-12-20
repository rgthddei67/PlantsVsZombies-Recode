#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "../GameApp.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace {
const glm::vec4 kSignalInk{54, 49, 35, 255}; // 信号解释正文颜色
const glm::vec4 kSignalGreen{52, 104, 49, 255}; // 信号解释标题颜色
using M = Workshop::Machine;
constexpr std::array kDemoReceivers{M::Feeder, M::PowerBox, M::Railgun}; // 演示按解锁进度显示这些接收设备
constexpr int kReasonLinesPerPage = 14; // 每页运行原因的显示行数，长电路可翻页查看完整诊断
void Text(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kSignalInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
}

/** 暂停不重算电路；所有正式界面明确这些灯是上次运行的结果。 */
std::string WorkshopScene::PausedSignalHint() const {
    if (!World().Unlocked(Workshop::Machine::Switch)) return {};
    if (World().State() == Workshop::Phase::Planning) return Workshop::Text("signal.planning");
    if (mPaused) return Workshop::Text("signal.paused");
    return {};
}

glm::vec4 WorkshopScene::SignalWireColor(int port, bool on) {
    const auto bright = port ? glm::vec4(255, 166, 55, 255) : glm::vec4(61, 170, 255, 255);
    return on ? bright : glm::vec4(bright.r * .63f, bright.g * .63f, bright.b * .63f, 210);
}

/** 端口身份使用固定颜色、线型与字母；信号变化只改变亮度，不能把 A/B 都改成紫色。 */
void WorkshopScene::DrawSignalWire(Graphics* g, Vector from, Vector to, int port, bool on, bool measuring) {
    const auto color = SignalWireColor(port, measuring || on);
    auto delta = to - from; const float length = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    if (length > 0) {
        const auto step = delta * (1 / length);
        if (port == 0) {
            g->DrawLine(from.x, from.y, to.x, to.y, color);
            g->DrawLine(from.x, from.y + 1, to.x, to.y + 1, color);
        } else for (float d = 0; d < length; d += 11) {
            const auto a = from + step * d, b = from + step * std::min(d + 7, length);
            g->DrawLine(a.x, a.y, b.x, b.y, color); g->DrawLine(a.x, a.y + 1, b.x, b.y + 1, color);
        }
    }
    const float half = measuring ? 13.f : 8.f;
    g->FillRect(to.x - half, to.y - 8, 2 * half, 16, glm::vec4(35, 43, 35, 245));
    g->DrawRect(to.x - half, to.y - 8, 2 * half, 16, SignalWireColor(port));
    Text(measuring ? "A量" : port ? "B" : "A", to.x - half + 3, to.y - 7, 12, SignalWireColor(port));
}

/** 两个输入只属于演示。预览设备切换后保留同一组输入，便于对照各自的响应。 */
void WorkshopScene::OpenSignalDemo(M receiver) {
    if (!World().Unlocked(M::Switch) || (mSignalDemo && mSignalDemo->IsActive())) return;
    mDemoInputs = {true,false};
    mDemoReceiver = receiver == M::PowerBox ? M::PowerBox
        : Workshop::IsArtillery(receiver) && World().Unlocked(M::Railgun) ? M::Railgun : M::Feeder;
    auto builder = GameMessageBox::Builder(Vector(550,300)).Panel(940,540);
    builder.Button("返回",Vector(885,47),Vector(105,36),16,[] {});
    for (int p = 0; p < 2; ++p) {
        builder.Button("",Vector(125,235 + p*76.f),Vector(188,45),17,[this,p] {
            mDemoInputs[p] = !mDemoInputs[p];
        },ResourceKeys::Textures::IMAGE_BUTTONSMALL,false);
    }
    for (int i = 0; i < std::ssize(kDemoReceivers); ++i) {
        const auto type = kDemoReceivers[i];
        builder.Button(Workshop::Describe(type).name,Vector(512+i*151.f,198),Vector(148,36),16,[this,type] {
            mDemoReceiver = type;
        },ResourceKeys::Textures::IMAGE_BUTTONSMALL,false);
    }
    mSignalDemo = builder.Show();
    for (int i = 0; i < std::ssize(kDemoReceivers); ++i)
        mSignalDemo->GetButton(3+i)->SetEnabled(World().Unlocked(kDemoReceivers[i]));
    mSignalDemo->SetCustomDraw([this](Graphics* g) { DrawSignalDemo(g); });
}

/** 先看同一对输入如何改变设备的决定，再横向比较逻辑门。示例假设设备已就绪。 */
void WorkshopScene::DrawSignalDemo(Graphics* g) {
    const auto [a,b] = mDemoInputs;
    const glm::vec4 paper{250,243,212,255}, gold{255,228,142,255}, active{168,255,141,255};
    const glm::vec4 muted{116,98,73,255}, blue{29,100,151,255}, orange{166,78,19,255};
    const auto tab = [&](int i, glm::vec4 color) {
        auto button = mSignalDemo->GetButton(i);
        if (!button->IsEnabled()) return;
        button->SetTextColor(color);
        button->SetHoverTextColor(glm::vec4(255,251,219,255));
        button->Draw(g);
    };
    g->FillRect(80,30,940,540,glm::vec4(235,225,184,255));
    g->DrawRect(80,30,940,540,kSignalGreen);
    Text("A、B 口怎么接？",111,49,25,kSignalGreen);
    Text(Workshop::Text("signal.demo.intro"),112,91,16);
    Text("独立演示 · 不改基地接线",635,58,15,muted);
    tab(0,gold);
    g->FillRect(108,125,884,46,glm::vec4(53,69,52,255));
    Text("真（TRUE） · 条件成立",130,138,17,active);
    Text("假（FALSE） · 条件不成立",365,138,17,paper);
    Text("蓝实线接 A 口",663,139,16,glm::vec4(137,218,255,255));
    Text("橙虚线接 B 口",826,139,16,gold);

    g->FillRect(108,185,884,198,paper);
    Text("点按钮切换信号",141,201,17,kSignalGreen);
    for (int port = 0; port < 2; ++port) {
        const bool on = mDemoInputs[port];
        auto button = mSignalDemo->GetButton(1+port);
        button->SetText(std::format("{}   {}",port ? "B" : "A",Workshop::SignalName(on)));
        tab(1+port,on ? active : paper);
        const auto from = button->GetCenter() + Vector(84,0);
        DrawSignalWire(g,from,Vector(378,port ? 313 : 272),port,on);
        g->FillCircle(from.x,from.y,4,SignalWireColor(port,on));
    }
    DrawMachineImage(g,mDemoReceiver,390,253,1.45f);
    Text(Workshop::Describe(mDemoReceiver).name,390,340,16,kSignalGreen);
    g->FillRect(489,203,1,160,glm::vec4(181,172,128,255));
    for (int i = 0; i < std::ssize(kDemoReceivers); ++i) tab(3+i,mDemoReceiver == kDemoReceivers[i] ? active : gold);
    const bool box = mDemoReceiver == M::PowerBox, rail = mDemoReceiver == M::Railgun;
    const auto action = box ? "供电" : rail ? "自动开火" : "送料";
    const auto destination = box ? (b ? "优先供电" : "普通供电")
        : rail ? (b ? "方案 2 · 铸帅" : "方案 1 · 叉车") : (b ? "方案 2 · 第 3 路" : "方案 1 · 第 1 路");
    Text(std::format("A 口管能否{}     {}  →  {}",action,a ? "真" : "假",a ? "允许" : "暂停"),525,248,17,blue);
    Text(std::format("B 口管{}     {}  →  {}",box ? "供电顺序" : rail ? "打谁" : "送到哪路",b ? "真" : "假",destination),525,282,17,orange);
    g->FillRect(515,319,451,47,a ? glm::vec4(213,233,184,255) : glm::vec4(237,215,184,255));
    const auto result = !a ? "A 为假，切换 B 也不会启动设备" : box ? (b ? "这组机器优先分电" : "这组机器按普通顺序分电")
        : rail ? (b ? "瞄准万军铸帅" : "瞄准装甲叉车") : (b ? "向第 3 路送弹" : "向第 1 路送弹");
    Text(result,534,331,18,a ? kSignalGreen : muted);

    Text("同样的输入接到逻辑门，会输出什么？",111,398,18,kSignalGreen);
    struct Example { M type; const char* rule; bool output; };
    const Example gates[] = {{M::And,"两个都真",a && b},{M::Or,"至少一个真",a || b},
        {M::Not,"只把 A 取反",!a},{M::Xor,"一真一假",a != b}};
    const int count = World().Unlocked(M::Xor) ? 4 : 3;
    const float step = 894.f / count;
    for (int i = 0; i < count; ++i) {
        const auto& gate = gates[i];
        const float x = 108 + step*i;
        g->FillRect(x,431,step-10,76,paper);
        g->FillRect(x,431,step-10,3,gate.output ? kSignalGreen : muted);
        Workshop::Cell cell;
        cell.type = gate.type; cell.signal = gate.output;
        DrawMachineVisual(g,cell,x+11,444,1,true,false);
        Text(std::format("{}  →  {}",Workshop::Describe(gate.type).name,gate.output ? "真" : "假"),x+73,445,17,
            gate.output ? kSignalGreen : muted);
        Text(gate.rule,x+73,474,14);
    }
    Text(Workshop::Text("signal.demo.tip"),111,524,15);
}

void WorkshopScene::OpenMachineReason(int index) {
    if (mLoadFailed || index < 0 || index >= Workshop::CellCount || World().Cells()[index].type == Workshop::Machine::Empty
        || (mReasonDialog && mReasonDialog->IsActive())) return;
    CancelMapGesture(); mTooltipLines.clear(); mReasonPage = 0;
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(930, 530);
    builder.Button("返回", Vector(885, 51), Vector(100, 34), 16, [] {});
    builder.Button("上一页", Vector(765, 517), Vector(100, 32), 14, [this] { --mReasonPage; }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("下一页", Vector(885, 517), Vector(100, 32), 14, [this] { ++mReasonPage; }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mReasonDialog = builder.Show();
    for (int i = 0; i < 3; ++i) mReasonDialog->GetButton(i)->SetTextColor(glm::vec4(255, 226, 135, 255));
    mReasonDialog->SetCustomDraw([this, index](Graphics* g) { DrawMachineReason(g, index); });
}

void WorkshopScene::DrawMachineReason(Graphics* g, int index) {
    if (!mReasonDialog || !mReasonDialog->IsActive()) return;
    const auto& cell = World().Cells()[index];
    g->FillRect(85, 35, 930, 530, glm::vec4(237, 227, 188, 255)); g->DrawRect(85, 35, 930, 530, kSignalGreen);
    Text(std::string(Workshop::Describe(cell.type).name) + " · 为什么这样运行", 120, 59, 24, kSignalGreen);
    const bool circuits = World().Unlocked(Workshop::Machine::Switch);
    if (circuits) {
        g->FillRect(120, 106, 395, 31, glm::vec4(42, 50, 43, 255));
        Text(Workshop::Text("signal.ports"), 133, 112, 16, glm::vec4(247, 229, 168, 255));
        Text(Workshop::Text("signal.last_signal"), 535, 113, 15);
    } else Text(Workshop::Text("signal.inspect"), 120, 113, 16);
    std::vector<std::string> lines;
    for (const auto& explanation : World().Explain(index)) {
        std::string line;
        for (size_t pos = 0; pos < explanation.size();) {
            const unsigned char byte = explanation[pos]; const size_t length = byte < 128 ? 1 : byte < 224 ? 2 : byte < 240 ? 3 : 4;
            const auto next = explanation.substr(pos, length);
            if (g->MeasureTextWidth(line + next, ResourceKeys::Fonts::FONT_FZCQ, 15) > 835) { lines.push_back(line); line.clear(); }
            line += next; pos += length;
        }
        lines.push_back(line);
    }
    const int pages = std::max(1, (static_cast<int>(lines.size()) + kReasonLinesPerPage - 1) / kReasonLinesPerPage);
    mReasonPage = std::clamp(mReasonPage, 0, pages - 1);
    for (int row = 0, at = mReasonPage * kReasonLinesPerPage; row < kReasonLinesPerPage && at < static_cast<int>(lines.size()); ++row, ++at)
        Text(lines[at], 120, 155 + row * 25.0f, 15);
    Text(PausedSignalHint(), 120, 532, 14, kSignalGreen);
    mReasonDialog->GetButton(1)->SetEnabled(mReasonPage > 0); mReasonDialog->GetButton(2)->SetEnabled(mReasonPage + 1 < pages);
    if (pages > 1) { Text(std::format("{} / {}", mReasonPage + 1, pages), 680, 530, 14); mReasonDialog->GetButton(1)->Draw(g); mReasonDialog->GetButton(2)->Draw(g); }
    mReasonDialog->GetButton(0)->Draw(g);
}
