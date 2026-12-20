#include "WorkshopScene.h"
#include "../GameApp.h"
#include <algorithm>
#include <format>

namespace {
using M = Workshop::Machine;
const glm::vec4 kInk{55, 61, 44, 255}; // 面板正文
const glm::vec4 kWater{33, 113, 128, 255}; // 已铺水管及井泵标注
const glm::vec4 kLoose{165, 72, 38, 255}; // 已脱落的水管
const glm::vec4 kSelected{255, 222, 77, 255}; // 当前选中的井格边框
const glm::vec4 kWhite{255, 251, 224, 255}; // 地图标记文字

/** 按实际工厂尺寸缩放全图，让井泵的可点区域和图标始终落在同一格。 */
struct PipeMapGrid {
    explicit PipeMapGrid(const Workshop::World& world) {
        size = std::min(520.f / world.Columns(), 420.f / world.FactoryRows());
        origin = Vector(400 - world.Columns() * size / 2, 320 - world.FactoryRows() * size / 2);
    }
    Vector Cell(int index) const {
        return origin + Vector(Workshop::FactoryColumn(index) * size, Workshop::FactoryRow(index) * size);
    }
    float size;
    Vector origin;
};

void Label(const std::string& text, float x, float y, int size, glm::vec4 color = kInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}

std::string WellLocation(int index) {
    return index < 0 ? "未接水源" : std::format("井（{}行{}列）", Workshop::FactoryRow(index) + 1, Workshop::FactoryColumn(index) + 1);
}
}

/** 每次从这根管的实际接头进入。点井只改预览，确认按钮才走正式铺管或拆管事务。 */
void WorkshopScene::OpenPipeMap(int pipe) {
    const PipeMapGrid grid(World());
    mPipeMapPump = World().ReactorAt(mConfigMachine).pumps[pipe];
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(900, 540);
    builder.Button("返回", Vector(870, 48), Vector(100, 32), 16, [] {});
    builder.Button("选择拆管", Vector(685, 410), Vector(255, 33), 16, [this] { mPipeMapPump = -1; },
        ResourceKeys::Textures::IMAGE_BUTTONSMALL, false, false);
    builder.Button("确认铺管", Vector(685, 455), Vector(255, 37), 16, [this, pipe] {
        if (SubmitAction(pipe == 0 ? "reactor_pipe1" : "reactor_pipe2", mConfigMachine, "", mPipeMapPump))
            mPipeMap->Close();
    }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false, false);
    for (int i = 0; i < Workshop::CellCount; ++i) {
        if (World().Cells()[i].type != M::WellPump) continue;
        builder.Button("", grid.Cell(i), Vector(grid.size, grid.size), 12, [this, i] { mPipeMapPump = i; },
            ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    }
    mPipeMap = builder.Show();
    mPipeMap->SetCustomDraw([this, pipe](Graphics* g) { DrawPipeMap(g, pipe); });
}

void WorkshopScene::DrawWellMarker(Graphics* g, Vector pos, float size, bool firstPipe, bool secondPipe) {
    const char* mark = firstPipe && secondPipe ? "1/2" : firstPipe ? "1" : secondPipe ? "2" : "井";
    const int font = size < 28 ? 12 : 16;
    const float width = g->MeasureTextWidth(mark, ResourceKeys::Fonts::FONT_FZJT, font) + 4;
    g->DrawRect(pos.x + 1, pos.y + 1, size - 2, size - 2, kWater);
    g->FillRect(pos.x + 1, pos.y + 1, width, font + 2, kWater);
    GameAPP::GetInstance().DrawText(mark, pos + Vector(3, 0), kWhite, ResourceKeys::Fonts::FONT_FZJT, font);
}

/** 两条管线始终画实际连接；同井合并管号，待选井单独描边。 */
void WorkshopScene::DrawPipeMap(Graphics* g, int pipe) {
    const auto& world = World();
    const auto& reactor = world.ReactorAt(mConfigMachine);
    const PipeMapGrid grid(world);
    const float size = grid.size, scale = size / kCellW;
    g->FillRect(100, 30, 900, 540, glm::vec4(234, 224, 182, 255));
    g->DrawRect(100, 30, 900, 540, kInk);
    Label(std::format("{}号管 · 水源地图", pipe + 1), 130, 54, 25);
    for (int row = 0; row < world.FactoryRows(); ++row) for (int col = 0; col < world.Columns(); ++col) {
        const int i = Workshop::FactoryIndex(row, col);
        const auto pos = grid.Cell(i);
        g->FillRect(pos.x, pos.y, size, size, (row + col) % 2 ? glm::vec4(174, 188, 144, 255) : glm::vec4(188, 199, 155, 255));
        g->DrawRect(pos.x, pos.y, size, size, glm::vec4(139, 153, 113, 255));
    }
    g->PushTransform();
    g->Translate(grid.origin.x, grid.origin.y);
    g->Scale(scale, scale);
    for (int i = 0; i < Workshop::CellCount; ++i) {
        const auto& cell = world.Cells()[i];
        if (cell.type != M::Empty)
            DrawMachineVisual(g, cell, Workshop::FactoryColumn(i) * kCellW + 7, Workshop::FactoryRow(i) * kCellH + 3, scale, true, false);
    }
    g->PopTransform();

    const auto station = grid.Cell(mConfigMachine);
    for (int p = 0; p < 2; ++p) {
        if (reactor.pumps[p] < 0) continue;
        const auto well = grid.Cell(reactor.pumps[p]);
        const float y = size * (p == 0 ? .35f : .65f);
        const auto color = reactor.loose[p] ? kLoose : kWater;
        for (int dy = -1; dy <= 1; ++dy)
            g->DrawLine(station.x + size * (p + .5f), station.y + y + dy, well.x + size / 2, well.y + y + dy, color);
    }
    g->DrawRect(station.x + 1, station.y + 1, 2 * size - 2, size - 2, kInk);
    g->FillRect(station.x + 1, station.y + 1, 17, 16, kInk);
    Label("核", station.x + 3, station.y + 1, 12, kWhite);
    bool hasWells = false;
    for (int i = 0; i < Workshop::CellCount; ++i) {
        if (world.Cells()[i].type != M::WellPump) continue;
        hasWells = true;
        const auto pos = grid.Cell(i);
        DrawWellMarker(g, pos, size, reactor.pumps[0] == i, reactor.pumps[1] == i);
        if (mPipeMapPump == i) for (int edge = 0; edge < 2; ++edge)
            g->DrawRect(pos.x + edge, pos.y + edge, size - 2 * edge, size - 2 * edge, kSelected);
    }

    Label("当前接法", 685, 116, 20);
    for (int p = 0; p < 2; ++p)
        Label(std::format("{}号管   {}{}", p + 1, WellLocation(reactor.pumps[p]), reactor.loose[p] ? " · 脱管" : ""),
            685, 156 + 32.f * p, 16, reactor.loose[p] ? kLoose : kWater);
    Label("核 = 本机　井 = 可选井泵", 685, 240, 15);
    Label("井上的 1、2 表示所接管号", 685, 265, 15);
    Label("黄框标出当前选中的井", 685, 290, 15);
    const bool prep = world.State() == Workshop::Phase::Planning;
    Label(std::format("选中   {}", WellLocation(mPipeMapPump)), 685, 325, 18);
    const bool changed = mPipeMapPump != reactor.pumps[pipe];
    const bool affordable = mPipeMapPump < 0 || world.Energy() >= Workshop::ReactorPipeCost;
    const auto hint = !hasWells ? "工厂里还没有井泵。"
        : !prep ? "袭击期间可查看水源位置。"
        : !changed ? "点地图上的井，预览改接位置。"
        : !affordable ? "阳光不足，无法铺管。"
        : mPipeMapPump < 0 ? "确认后拆除这根管。" : "确认后将这根管接到选中的井。";
    Label(hint, 685, 365, 15);
    const auto detach = mPipeMap->GetButton(1), confirm = mPipeMap->GetButton(2);
    detach->SetEnabled(prep && reactor.pumps[pipe] >= 0 && mPipeMapPump >= 0);
    confirm->SetEnabled(prep && changed && affordable);
    confirm->SetText(mPipeMapPump < 0 ? "确认拆管" : std::format("确认铺管 · {} 阳光", Workshop::ReactorPipeCost));
    for (int i = 0; i < 3; ++i) {
        const auto button = mPipeMap->GetButton(i);
        if (button->IsEnabled()) {
            button->SetTextColor(kWhite);
            button->Draw(g);
        }
    }
}
