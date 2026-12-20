"""工坊精英的正式签约、名单、技能、存档与主菜单图鉴。只在 AutoTest 输出目录操作隔离基地。"""
import json
import sys

from verify_workshop_automation import ROOT, Run

NAMES = ["RIVET_SHIELD", "LINE_CUTTER", "WALL_BREAKER", "OVERDRIVE_FOREMAN",
         "ARMORED_FORKLIFT", "FURNACE_GIANT", "LEGION_MARSHAL"]
HEALTH = [7000, 12800, 23000, 14800, 16000, 26000, 24000]
SHIELD = 13600
KEYS = ["ZOMBIE_" + name for name in NAMES]
LABELS = ["铆盾工", "截料工", "破壁锤手", "超频领班", "装甲叉车", "熔炉巨尸", "万军铸帅"]


def offer(contract=17):
    return [("/state/commissions/offers/4/" + k, v) for k, v in
            dict(challenge=contract, difficulty=2, goal=5, target=1, remaining=0, timeLimit=0,
                 sunReward=39600, blueprint=9, reactorKits=0).items()]


def legion():
    t = Run("legion", wave=141, blueprints=(1, 2))
    t.op("show_zombie_hp", on=False)
    commander = KEYS[-1]

    def advance(seconds):
        t.act("pause")
        t.op("wait_seconds", value=seconds)
        t.act("pause")

    def capture(label):
        t.op("wait_frames", value=3)
        t.shot(label)
        t.dump(label)
        t.save(label + "_save")

    def start():
        t.act("start")
        t.act("pause")
        t.save("held")
        # 两个计划名额放入撑杆，便于把所有召唤步兵与本波名单分开。
        t.load("held", [("/state/assaultTypes", [2, 2]), ("/state/formations", []), ("/state/remainingSpawns", 2), ("/state/spawnClock", 5)])
        # 固定晴天，避免开波雨势渐变把额外的天气倍率混入步态、啃食和死亡轨断言。
        t.op("set_weather", intensity="CLEAR", duration=100)

    def cut(index, amount):
        t.op("damage_zombie", type=KEYS[index], source="PLANT", damage=amount,
             **({"plantType": "PLANT_WINTERMELON", "penetrateShield": True} if not index else {}))

    for row in (1, 2, 3):
        t.plant("ice_nut", row, 1)
        t.plant("ice_nut", row, 2)
    start()
    t.op("spawn_zombie", type=commander, row=2, x=720)
    advance(.38)
    capture("march")
    # 用同一临近发令快照测持续冰缓、两种常驻免疫、麻痹、正常出兵和阵中读档。
    advance(1.82)
    capture("signal")
    advance(.64)
    capture("open")
    advance(.42)
    capture("army")
    t.act("save")
    t.act("reload")
    capture("restored")
    advance(.60)
    capture("closed")
    # 出完首令后保存，同一实体恢复时不能重新获得入场的急行军倍率。
    t.load("closed_save")
    t.dump("closed_restored")
    t.load("signal_save", [("/battle/zombies/0/frozenTimer", 2.4), ("/battle/zombies/0/butterTimer", 2.4)])
    t.op("apply_zombie_control", row=2, effect="FROZEN", expectedApplied=False)
    t.op("butter_zombie", row=2, expectedApplied=False)
    t.op("apply_zombie_control", row=2, effect="PARALYSIS", duration=2.4)
    advance(1.2)
    capture("paralyzed")
    t.load("signal_save")
    t.op("apply_zombie_control", row=2, effect="SLOW", duration=30)
    advance(1.67)
    capture("chilled")
    advance(5.18)
    capture("second")
    advance(5.)
    capture("third")
    advance(5.)
    capture("fourth")
    # 反复召唤不依赖在场人数。断旗只取消余下出兵，不回收已出阵实体。
    t.load("army_save")
    cut(6, HEALTH[6] * 74 // 100)
    advance(.48)
    capture("silenced")
    t.op("assert_state", path="encounteredWorkshopElites", equals=0)

    # 委托刚开放时军令节奏相同，普通门盾和橄榄球开路，尚不连发巨人。
    t.act("reset")
    t.load("planning", [("/state/completedWaves", 69), ("/guideSeenWave", 69)])
    start()
    t.op("spawn_zombie", type=commander, row=0, x=720)
    advance(3.9)
    capture("reserve")
    advance(5.)
    capture("reserve_second")

    # 百波首遇巨人。先用普通铁门，只在第一轮派巨人，下一轮转回轻装。
    t.act("reset")
    t.load("planning", [("/state/completedWaves", 99), ("/guideSeenWave", 99)])
    start()
    t.op("spawn_zombie", type=commander, row=4, x=720)
    advance(8.9)
    capture("first_heavy")

    # 七种装备在同样的血量比例下取证，分离铆盾与本体、开炉与炉壁破损。
    t.act("reset")
    t.load("planning")
    start()
    for index, row, x in [(0, 0, 640), (1, 1, 470), (3, 2, 470), (4, 3, 472),
                          (2, 1, 934), (5, 4, 933), (6, 2, 662)]:
        t.op("spawn_zombie", type=KEYS[index], row=row, x=x)
    advance(.15)
    capture("fresh")
    for i, hp in enumerate(HEALTH):
        cut(i, hp * 40 // 100)
    capture("worn")
    for i, hp in enumerate(HEALTH):
        cut(i, hp * (35 if i in (2, 4, 5) else 15) // 100)
    capture("broken")
    t.act("save")
    t.act("reload")
    capture("reloaded")
    for i in (0, 1, 3, 6):
        cut(i, HEALTH[i] // 6)
    advance(.28)
    capture("dropped")
    # 行军中直接击倒，死亡轨不能沿用步态加速。两名巨人各自沿用出生时的基础倍率。
    for i in (2, 5):
        cut(i, HEALTH[i])
    advance(.1)
    t.dump("giants_dying")
    t.act("reset")
    t.load("planning")
    t.plant("ice_nut", 0, 7)
    start()
    t.op("spawn_zombie", type=commander, row=0, x=880)
    advance(.6)
    t.dump("early_bite")
    t.write()


def generate():
    t = Run("elites", wave=141, blueprints=(1, 2))

    def click(control):
        t.op("click", target="workshop_control", control=control, hold_frames=8, trace=True)
        t.op("wait_frames", value=8)

    def spawn(index, row, x):
        t.op("spawn_zombie", type=KEYS[index], row=row, x=x)

    def damage(index, amount, **extra):
        t.op("damage_zombie", type=KEYS[index], source="PLANT", damage=amount, **extra)

    def advance(seconds):
        t.act("pause")
        t.op("wait_seconds", value=seconds)
        t.act("pause")

    def start_held():
        t.act("start")
        t.act("pause")
        t.save("held")
        # 留空初段，避免自然刷出的单位改变单技能证据；下半段另走完整正式名单。
        t.load("held", [("/state/assaultTypes", [0, 0]), ("/state/formations", []), ("/state/remainingSpawns", 2), ("/state/spawnClock", 5)])

    def capture(name):
        t.dump(name)
        t.shot(name)
        t.save(name + "_save")

    def planning(changes=()):
        t.act("reset")
        t.load("planning", changes)

    # 单独观察铆盾、预警、重击、同路鼓舞和两格喷火。前排位于第4列。
    for row in (2, 4):
        for col in (2, 3):
            t.plant("ice_nut", row, col)
    start_held()
    for index, row, x in [(0, 0, 616), (1, 1, 701), (2, 2, 610), (3, 3, 618), (5, 4, 610)]:
        spawn(index, row, x)
    for i in range(8):
        t.spawn(3, 710 + i * 40)
    t.spawn(1, 920)
    advance(.4)
    capture("workers")
    t.op("apply_zombie_control", row=2, effect="SLOW", expectedApplied=False)
    t.op("apply_zombie_control", row=3, index=1, effect="SLOW", duration=20)
    damage(0, 5200)
    damage(0, 200, plantType="PLANT_WINTERMELON", penetrateShield=True)
    damage(5, 200)
    advance(1.18)
    capture("windup")
    t.act("save")
    t.act("reload")
    t.save("windup_restored")
    damage(0, 5200)
    advance(1.14)
    capture("impact")
    damage(0, 4000)
    advance(.23)
    t.shot("broken")
    advance(1.22)
    capture("after")
    t.act("save")
    t.act("reload")
    t.save("after_restored")
    advance(.45)
    t.save("after_resumed")
    t.op("assert_state", path="encounteredWorkshopElites", equals=0)
    advance(4.1)
    t.op("apply_zombie_control", row=2, effect="SLOW")
    t.dump("cooled")

    # 未提交的工具可以被击杀打断。车辆首撞后熄火，复读不会再扣一次。
    planning()
    t.plant("ice_nut", 2, 4)
    t.plant("ice_nut", 2, 3)
    start_held()
    spawn(4, 2, 800)
    spawn(1, 0, 750)
    spawn(3, 4, 660)
    advance(.35)
    capture("charge")
    advance(1.65)
    damage(1, HEALTH[1] * 83 // 100)
    damage(3, HEALTH[3] * 81 // 100)
    advance(.4)
    capture("stalled")
    t.act("save")
    t.act("reload")
    t.save("stall_restored")
    advance(1.83)
    capture("interrupted")

    # 同一条射线，先测持盾拦截，再测破盾后的下一轮贯穿。
    planning([("/state/lanes/0/ammo", 40), ("/state/lanes/0/plainQuota", 60)])
    t.plant("pea", 0, 0)
    t.plant("heavy_gatling", 0, 0)
    start_held()
    t.spawn(0, 570, KEYS[0])
    t.spawn(0, 700, "ZOMBIE_BUCKET")
    advance(3.2)
    t.save("blocked")
    damage(0, SHIELD + 400)
    advance(2.1)
    t.save("pierced")

    # 该种子在第142波抽到5个自然名额，三人委托替掉其中1个，七个名额包含全部六种。
    planning(offer() + [("/state/spawnRandom", 176)])
    t.act("view_factory")
    click("commissions")
    t.shot("offers")
    click("commission_details_4")
    t.shot("details")
    t.esc()
    click("commission_accept_4")
    click("commission_close")
    t.dump("signed")
    click("start")
    t.shot("forecast")
    t.dump("forecast")
    t.esc()
    t.act("start")
    t.act("pause")
    t.check("waveChallenge", 76)
    t.check("remainingSpawns", 749)
    t.op("assert_state", path="encounteredWorkshopElites", equals=0)
    t.save("booked")
    t.act("commission_abandon", 0)
    t.save("abandoned")
    # 每次仅前移出兵游标；下一个品种和路线仍由本次正式抽选的名单与出兵时钟提供。
    for i, slot in enumerate([53, 160, 268, 374, 481, 589, 695]):
        t.load("booked", [("/state/spawned", slot), ("/state/remainingSpawns", 749 - slot),
                          ("/state/spawnClock", .02)])
        advance(.05)
        t.dump(f"arrived{i}")
    t.op("assert_state", path="encounteredWorkshopElites", equals=63)
    # 收波到时仍有委托目标留场，同样可以领奖。
    t.load("booked", [("/state/spawned", 589), ("/state/remainingSpawns", 160), ("/state/spawnClock", .01)])
    advance(.05)
    t.save("alive")
    t.load("alive", [("/state/spawned", 749), ("/state/remainingSpawns", 0), ("/state/tailRemaining", .02)])
    t.act("pause")
    t.op("wait_workshop_wave", wave=142, timeout=10)
    t.save("completed")
    t.act("commission_claim", 0)
    t.save("claimed")
    t.act("reset")
    t.load("planning", offer(19) + [("/state/spawnRandom", 214)])
    t.act("view_factory")
    click("commissions")
    click("commission_details_4")
    t.shot("marshal_details")
    t.esc()
    click("commission_accept_4")
    click("commission_close")
    click("start")
    t.shot("marshal_forecast")
    t.esc()
    t.act("start")
    t.act("pause")
    t.save("twins")
    for label, slot in [("natural", 53), ("named", 374)]:
        t.load("twins", [("/state/spawned", slot), ("/state/remainingSpawns", 749 - slot), ("/state/spawnClock", .02)])
        advance(.05)
        t.dump(label)
        t.act("save")
        t.act("reload")
        t.dump(label + "_loaded")
    t.op("assert_state", path="encounteredWorkshopElites", equals=127)
    # 只保留正式点名的铸帅。钟匠锚定后将其打倒，重读锚点，复生不能丢失倍率或重复发令。
    t.save("named_held")
    t.load("named_held", [("/state/spawned", 749), ("/state/remainingSpawns", 0),
                          ("/battle/zombies/0/paralysisTimer", 12)])
    t.spawn(1, 860, "ZOMBIE_POLAR_CLOCKMAKER")
    t.act("pause")
    t.op("wait_value", path="workshop.temporalAnchorCount", equals=1, timeout=15)
    t.act("pause")
    t.check("temporalAnchorTargetCount", 2)
    t.save("anchor")
    damage(6, 100000)
    advance(.25)
    t.save("down")
    t.load("down", [("/battle/temporalAnchors/0/timer", .2)])
    advance(.42)
    t.check("temporalAnchorCount", 0)
    t.dump("rewound")

    # 三路围攻叠加两段攻坚，七个名额含同型的点名/自然铸帅。开波后放弃委托仍按原名单结算。
    planning(offer(14) + [("/state/completedWaves", 159), ("/guideSeenWave", 159),
                          ("/state/difficulty", 2), ("/state/spawnRandom", 46)])
    t.act("view_factory")
    click("commissions")
    click("commission_details_4")
    t.shot("vanguard_details")
    t.esc()
    click("commission_accept_4")
    click("commission_close")
    t.dump("vanguard_signed")
    click("start")
    t.shot("vanguard_forecast")
    t.dump("vanguard_forecast")
    t.esc()
    t.act("start")
    t.act("pause")
    t.check("waveChallenge", 92)
    t.check("remainingSpawns", 1929)
    t.act("commission_abandon", 0)
    t.save("vanguard_frozen")
    for i, slot in enumerate([235, 314, 688, 964, 1337, 1417, 1792]):
        t.load("vanguard_frozen", [("/state/spawned", slot), ("/state/remainingSpawns", 1929 - slot),
                                   ("/state/spawnClock", .02)])
        advance(.05)
        t.dump(f"vanguard{i}")
    t.act("reset")
    t.op("set_adventure_level", level=1)
    t.op("goto_zombie_almanac")
    t.op("wait_frames", value=35)
    t.op("assert_state", path="zombieAlmanacEntryCount", equals=7)
    for i, key in enumerate(KEYS):
        t.op("move_mouse", x=106 + i * 80, y=156)
        t.point(106 + i * 80, 156)
        t.op("wait_frames", value=15)
        t.op("assert_state", path="zombieAlmanacSelected", equals=key)
        t.shot("almanac_" + str(i))
    t.write()


def output(group, name):
    path = ROOT / "out" / ("smoke_workshop_" + group) / (name + ".json")
    return json.loads(path.read_text("utf-8"))


def verify_elites(group="elites"):
    def data(label):
        return output(group, label)

    def state(label):
        return data(label)["workshop"]

    def actor(label, ident):
        return state(label)["nativeZombiesByID"][str(ident)]

    def saved(label, ident):
        return next(z for z in data(label)["battle"]["zombies"] if z["id"] == ident)

    assert data("status")["status"] == "passed"
    assert state("workers")["resourcesReady"]
    assert actor("workers", 1)["shieldHp"] == SHIELD
    assert (actor("windup", 1)["shieldHp"], actor("windup", 1)["hp"]) == (SHIELD - 5200, HEALTH[0] - 200)
    assert actor("impact", 1)["shieldHp"] == SHIELD - 10400
    assert (actor("after", 1)["shieldHp"], actor("after", 1)["hp"]) == (0, HEALTH[0] - 200)
    assert saved("blocked", 1)["shieldHealth"] < SHIELD and saved("blocked", 2)["helmHealth"] == 1100
    assert saved("pierced", 1)["shieldHealth"] == 0 and saved("pierced", 2)["helmHealth"] < 1100
    for ident in (2, 3, 4, 5):
        before = saved("windup_save", ident)["extraData"]
        assert before == saved("windup_restored", ident)["extraData"]
        if ident in (2, 4):
            assert 0 < actor("windup", ident)["toolWarning"] < 2.8
        else:
            assert not before["hasImp"] and not before["smashApplied"]
    assert state("windup")["foundrySubmissions"] == [3, 1, 1]
    assert 0 < actor("windup", 1)["heat"] < actor("windup", 5)["heat"]
    assert actor("windup", 5)["hp"] == HEALTH[5] - 400
    plants = state("after")["nativePlantsByCell"]
    assert "2_3" not in plants and plants["2_2"]["hp"] == 8000
    assert plants["4_2"]["hp"] == plants["4_3"]["hp"] == 2600
    assert actor("after", 5)["flameVisible"]
    assert {z["id"] for z in state("after")["nativeZombies"] if z["drumStacks"]} == set(range(6, 12))
    assert actor("windup", 6)["chilled"] and not actor("after", 6)["chilled"]
    assert actor("cooled", 3)["heat"] == 0 and actor("cooled", 3)["chilled"]
    cut = state("after")["supplyCut"]
    assert 4 < cut[1] <= 5 and sum(cut) == cut[1]
    assert data("after_restored")["state"]["supplyCut"] == cut
    assert 0 < data("after_resumed")["state"]["supplyCut"][1] < cut[1]
    assert not any(state("interrupted")["supplyCut"])
    assert not any(z["drumStacks"] or z.get("toolVisible") for z in state("interrupted")["nativeZombies"])
    assert actor("charge", 1)["moveSpeed"] > 0 and actor("stalled", 1)["moveSpeed"] == 0
    assert actor("stalled", 1)["forksVisible"] and set(state("stalled")["nativePlantsByCell"]) == {"2_3"}
    truck = saved("stalled_save", 1)["extraData"]
    assert truck["impacted"] and 0 < truck["stall"] <= 3 and truck == saved("stall_restored", 1)["extraData"]
    assert all(ice["timer"] == 0 for ice in data("stalled_save")["battle"]["iceTrails"])
    assert data("booked")["state"]["assaultTypes"] == data("abandoned")["state"]["assaultTypes"]
    assert data("abandoned")["state"]["waveChallenge"] == 76
    forecast = data("forecast")["gameMessageBox"]["message"]
    assert state("signed")["forecast"] == forecast and "×1.5" in forecast
    mask = 0
    for slot, index in enumerate([0, 4, 1, 3, 2, 5, 0]):
        label = "arrived" + str(slot)
        z = actor(label, 1)
        mask |= 1 << index
        assert data(label)["encounteredWorkshopElites"] == mask
        assert z["type"] == 69 + index and z["maxHp"] == HEALTH[index] * (1.5 if slot % 2 else 1)
        assert f'{z["row"] + 1}路{LABELS[index]}' in forecast
    completed = data("completed")["state"]
    assert saved("completed", 1)["bodyHealth"] > 0 and saved("completed", 1)["bodyMaxHealth"] == HEALTH[5] * 1.5
    assert completed["commissions"]["active"][0]["status"] == 2 and completed["completedWaves"] == 142
    claimed = data("claimed")["state"]
    assert not claimed["commissions"]["active"] and claimed["energy"] - completed["energy"] >= 39599
    assert data("twins")["state"]["assaultTypes"].count(75) == 2
    for label, ratio in (("named", 1.5), ("natural", 1)):
        for suffix in ("", "_loaded"):
            z = actor(label + suffix, 1)
            assert z["type"] == 75 and z["hp"] == z["maxHp"] == HEALTH[6] * ratio
    stamp = next(z for z in data("anchor")["battle"]["temporalAnchors"][0]["targets"] if z["type"] == 75)
    assert stamp["workshopEliteMaxHealth"] == HEALTH[6] * 1.5
    restored = actor("rewound", 1)
    assert not restored["dying"] and restored["hp"] == restored["maxHp"] == HEALTH[6] * 1.5
    assert restored["orders"] == 0 and restored["moveSpeed"] == 0
    vanguard = data("vanguard_forecast")["gameMessageBox"]["message"]
    assert vanguard == state("vanguard_signed")["forecast"] and "点名×2.25" in vanguard and "自然精英×1.25" in vanguard
    assert "4路 13秒 铆盾工 → 17秒 万军铸帅(委)" in vanguard and "2路 68秒 破壁锤手 → 72秒 装甲叉车(委)" in vanguard
    assert "5路 35秒 万军铸帅" in vanguard and vanguard.count("(委)") == 2
    for i, (row, index) in enumerate([(4, 0), (4, 6), (5, 6), (5, 1), (2, 2), (2, 4), (1, 2)]):
        z = actor(f"vanguard{i}", 1)
        assert z["row"] + 1 == row and z["type"] == 69 + index
        assert z["maxHp"] == HEALTH[index] * (2.25 if i in (1, 5) else 1.25)
    assert actor("vanguard0", 1)["shieldHp"] == SHIELD * 1.25
    print("PASS", group, "equipment, damage, control, contract bonus, vanguard pairs, forecast and survival reward")


def verify_legion(group="legion"):
    def doc(n):
        return output(group, n)

    def state(n):
        return doc(n)["workshop"]

    def commander(n):
        return next(z for z in state(n)["nativeZombies"] if z["type"] == 75)

    def saved(n):
        return doc(n + "_save")["battle"]["zombies"]

    def party(n):
        return {z["id"]: z["row"] for z in saved(n) if z["type"] not in (2, 75)}

    assert doc("status")["status"] == "passed"
    assert state("march")["resourcesReady"] and state("march")["orderSubmissions"] == [0, 0, 0]
    assert commander("march")["banner"] and commander("march")["armor"] and commander("march")["toolVisible"]
    assert commander("march")["animMultiplier"] == 2
    assert commander("early_bite")["eating"] and commander("early_bite")["animMultiplier"] == 1
    for label in ("signal", "army", "restored", "closed", "closed_restored"):
        assert commander(label)["animMultiplier"] == 1, label
    assert commander("closed")["moveSpeed"] == commander("closed_restored")["moveSpeed"] > 0
    assert commander("closed")["orders"] == commander("closed_restored")["orders"] == 1
    base = {z["id"]: z["extraData"]["animSpeedMultiplier"] for z in saved("dropped") if z["type"] in (71, 74)}
    dying = {z["id"]: z["animMultiplier"] for z in state("giants_dying")["nativeZombies"] if z["dying"]}
    assert len(base) == 2 and all(dying.get(key) == speed for key, speed in base.items())
    assert 0 < commander("signal")["orderProgress"] < commander("open")["orderProgress"] < 1
    stopped = commander("paralyzed")
    assert stopped["chilled"] and not stopped["buttered"] and stopped["frozenSeconds"] == 0
    assert commander("signal")["orderProgress"] == stopped["orderProgress"]
    for n in ("signal", "open", "army", "restored", "paralyzed"):
        assert state(n)["orderSubmissions"] == [1, 3, 3], n
    for label in ("army", "restored"):
        guard = [z for z in saved(label) if z.get("roofMarshalAssaultTimer", 0) > 0]
        assert len(guard) == 6 and all(z["roofMarshalAssaultMoveMultiplier"] > 2 for z in guard)
        assert all(z["bodyMaxHealth"] in (270, 3000) for z in guard)
        assert {z["row"] for z in guard} == {1, 2, 3}
    assert party("army") == party("restored") == party("silenced")
    n = commander("army")["dispatched"]
    assert 0 < n == len(party("army")) < 24 and n % 3 == 0
    assert commander("restored")["dispatched"] == n
    assert commander("silenced")["order"] == 3 and not commander("silenced")["banner"]
    assert state("silenced")["orderSubmissions"] == [0, 0, 0]
    for label, count, runners in (("reserve", 24, [0, 1, 2]), ("reserve_second", 60, [0, 1, 1, 2, 2])):
        assert len(party(label)) == count and set(party(label).values()) == {0, 1, 2}
        assert sorted(q["row"] for q in saved(label) if q["type"] == 7) == [0, 1, 2]
        assert sorted(q["row"] for q in saved(label) if q["type"] == 8) == runners
        assert all(q["type"] in (0, 1, 2, 7, 8, 75) for q in saved(label))
    assert len(party("first_heavy")) == 60
    first_heavy = saved("first_heavy")
    assert not any(q["type"] == 13 for q in first_heavy)
    for unit in (7, 34):
        assert sorted(q["row"] for q in first_heavy if q["type"] == unit) == [2, 3, 4]
    # 冰缓持续到第三令后，普通出兵的干扰只用类型排除，不以场上总数冒充召唤数。
    for label, rounds, count in [("closed", 1, 24), ("chilled", 1, 24), ("second", 2, 60),
                                 ("third", 3, 108), ("fourth", 4, 156)]:
        z = commander(label)
        assert z["orders"] == rounds and z["dispatched"] == 0
        assert label == "closed" or z["chilled"]
        assert len(party(label)) == count
        assert all(list(party(label).values()).count(row) == count // 3 for row in (1, 2, 3))
        # 只有两翼的头排使用限伤门，本路留出集火窗口，后续军令不再叠限伤门。
        assert sorted(q["row"] for q in saved(label) if q["type"] == 13) == [1, 3]
        assert [q["row"] for q in saved(label) if q["type"] == 7 and q["row"] == 2] == [2]
        giants = [q["row"] for q in saved(label) if q["type"] == 34]
        heavy = min(rounds, 3)
        assert [giants.count(row) for row in (1, 2, 3)] == [heavy, 1, heavy]
        assert all(q["bodyMaxHealth"] == 270 for q in saved(label) if q["type"] in (0, 3))
        assert state(label)["orderSubmissions"] == [0, 0, 0]
    for label, stage in (("fresh", 0), ("worn", 1), ("broken", 2), ("reloaded", 2)):
        units = {z["type"]: z for z in state(label)["nativeZombies"]}
        assert set(units) == set(range(69, 76)) and all(z["wear"] == stage for z in units.values())
        assert units[69]["shieldHp"] == SHIELD
        assert all(units[i]["cap"] for i in (69, 70, 71, 72, 75))
        assert all(units[i]["toolVisible"] for i in (70, 72, 75))
        assert units[75]["banner"] and units[75]["armor"]
    for z in state("dropped")["nativeZombies"]:
        if z["type"] in (69, 70, 72, 75):
            assert not z["cap"] and not z["toolVisible"]
    assert not commander("dropped")["banner"] and commander("dropped")["armor"]
    print("PASS", group, "three gates, freeze/butter immunity, slow, paralysis, save/load and 7 damage profiles")


if __name__ == "__main__":
    if "--generate" in sys.argv:
        generate()
        legion()
        generated = ROOT / "generated"
        for group in ("elites", "legion"):
            stem = "smoke_workshop_" + group
            script = json.loads((generated / (stem + ".json")).read_text("utf-8"))
            for backend in ("noinstance", "opengl"):
                script["name"] = stem + "_" + backend
                (generated / (script["name"] + ".json")).write_text(json.dumps(script, indent=2), encoding="utf-8")
    elif "--elites" in sys.argv:
        verify_elites()
    elif "--legion" in sys.argv:
        verify_legion()
    else:
        verify_elites()
        verify_legion()
        if "--matrix" in sys.argv:
            for suffix, mode in (("", "selected=vulkan noInstance=no"), ("_noinstance", "selected=vulkan noInstance=yes"),
                                 ("_opengl", "selected=opengl")):
                for base, check in (("elites", verify_elites), ("legion", verify_legion)):
                    stem = "smoke_workshop_" + base + suffix
                    folder = ROOT / "out" / stem
                    assert mode in (folder / "run.log").read_text("utf-8"), stem
                    script = json.loads((ROOT / "generated" / (stem + ".json")).read_text("utf-8"))
                    for command in script["commands"]:
                        if command["op"] == "screenshot":
                            assert (folder / command["name"]).stat().st_size > 0, (stem, command)
                    if suffix:
                        check(base + suffix)
