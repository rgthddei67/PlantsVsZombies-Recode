// 万军铸帅：玉焰与金色炉火。xyzw 分别为阶段进度、列阵拍数、门序号和包围框宽高比。
// 光芯、暗部、金属边缘按预乘 alpha 合成，uv 朝下。世界暂停时所有相位都冻结。
const vec3 LEGION_JADE = vec3(.04, .98, .73);
const vec3 LEGION_GOLD = vec3(1., .62, .09);
const vec3 LEGION_INK = vec3(.042, .021, .063);
const vec3 LEGION_HOT = vec3(1., .977, .67);
const float LEGION_TAU = 6.28318531;

vec4 lgPaint(vec4 dst, vec3 rgb, float alpha) {
    float a = clamp(alpha, 0., 1.);
    return vec4(rgb * a, a) + dst * (1. - a);
}

float lgInside(float d) {
    float aa = max(.002, fwidth(d) * .64);
    return 1. - smoothstep(-aa, aa, d);
}

// 切面高光和两侧不同色的散光，金属内缘刻出一条暗槽。
vec4 lgGilt(vec4 base, float d, float thickness, float gloss) {
    vec4 r = lgPaint(base, vec3(.95,.23,.02), .48 * exp(-abs(d) * 27.));
    r = lgPaint(r, LEGION_INK, .94 * lgInside(abs(d) - thickness - .015));
    vec3 gold = mix(vec3(.69,.19,.014), LEGION_HOT, clamp(gloss - d * 12.,0.,1.));
    return lgPaint(r, gold, lgInside(abs(d) - thickness));
}

float lgHash(float x) { return fract(sin(x * 15.739 + 2.312) * 4375.485); }

// 一次只采样当前列的火星，不逐粒循环。横向风与拖尾随高度一起变化。
float lgSparks(vec2 p, float t, float count) {
    float col = floor(p.x * count);
    float seed = lgHash(col);
    float age = fract(t * (.55 + .65 * seed) + lgHash(col + 7.));
    vec2 q = vec2(fract(p.x * count) - .5 - .26 * sin(age * 7. + col), p.y - .71 + 1.62 * age);
    float d = abs(q.x / count) + abs(q.y) * .52;
    return (lgInside(d - .014) + .4 * exp(-d * 34.)) * sin(age * 3.141593);
}

// 八面兵符轮盘。铜齿与玉叶反向旋合，中心始终露出角色及其损伤阶段。
vec4 lgMandate(vec2 p, float t, float f, float beat) {
    float pulse = beat < 0. ? 0. : exp(-fract(beat) * 5.);
    float a = atan(p.y, p.x + .00001), r = length(p);
    float spin = t * .62 + .24 * sin(t * 2.4);
    float bloom = .6 + .4 * smoothstep(0., .68, f);
    float rise = beat < 0. ? bloom : 1.;
    float rail = r - (.65 * rise + .018 * pulse);
    float leaf = abs(fract((a + spin) * 8. / LEGION_TAU + .5) - .5) * 2.;
    float tooth = abs(fract((a - spin) * 16. / LEGION_TAU + .5) - .5);
    float crest = .074 * (1. - smoothstep(.18,.22,tooth));
    float metal = max(rail - crest, -rail - .062);
    float glint = .58 + .42 * cos(3. * a - t * 4.);
    vec4 c = vec4(0.);
    // 先画流动的双色焰尾，轮廓被金边压住。
    float wind = .5 + .5 * sin(5. * a - t * 3. + 2. * sin(a * 8. + rail * 13. + t * 2.));
    float jets = smoothstep(.035,.085,rail) * (1. - smoothstep(.09,.27 + .04 * wind,rail));
    c = lgPaint(c, vec3(.016,.24,.26), jets * .48);
    c = lgPaint(c, LEGION_JADE, jets * (.18 + .72 * wind) * exp(-abs(rail - .12 - .09 * wind) * 12.));
    // 旋转的玉焰带有明亮内脊和不规则分叉，金属盘本身保持稳定。
    float wake = smoothstep(.18, .82, wind) * jets;
    c = lgPaint(c, vec3(.25, 1., .81), wake * exp(-abs(rail - .088 - .084 * wind) * 39.));
    c = lgPaint(c, LEGION_HOT, wake * exp(-abs(rail - .095 - .125 * wind) * 94.));
    c = lgPaint(c, LEGION_INK, lgInside(metal) * .9);
    c = lgGilt(c, metal, .011, glint);
    c = lgPaint(c, LEGION_HOT, lgInside(abs(rail + .031) - .009) * step(.15,tooth));
    // 上下层菱形的内凹面构成令箭，留一条明亮中脊。
    float tip = max(abs(rail - .12) * .75 + leaf * .49 - .126, .072 - rail - leaf * .36);
    c = lgPaint(c, vec3(.01,.34,.39), lgInside(tip));
    c = lgGilt(c, tip, .012, glint);
    c = lgPaint(c, vec3(.74,1.,.86), lgInside(tip + .035) * (.3 + .68 * glint));
    float sweep = pow(.5 + .5 * cos(a * 2. - 6. * t), 8.);
    c = lgPaint(c, vec3(.86,1.,.71), exp(-abs(rail + .07) * 25.) * (sweep + .5 * pulse));
    c = lgPaint(c, LEGION_HOT, lgSparks(p,t,16.) * smoothstep(.30,.62,r));
    return c * (1. - smoothstep(.88,1.,r));
}

// 门内两层有景深的兵阵剪影。前排铠甲、缨盔、长矛在热浪里逐列显形。
float lgGuard(vec2 p, float time, float shift) {
    float index = floor(p.x * 3. + .5);
    vec2 v = vec2(p.x * 3. - index, p.y + .024 * sin(index * 3. + time * 9.) + shift);
    float spear = min(max(abs(v.x - .335) - .023, -.24 - v.y), abs(v.x - .335) + abs(v.y + .27) * .66 - .075);
    float hood = length(vec2(v.x, v.y * 2.9)) - .209;
    float crest = abs(v.x + .015) + abs(v.y + .09) * 1.5 - .060;
    float chest = max(abs(v.x) * .66 - .21, .07 + abs(v.x) * .25 - v.y);
    return lgInside(min(min(hood, crest), min(chest, spear)));
}

// 一道开合的铸门：双折檐、铜柱、炉火深处的队列与脚下流淌的热金属。
vec4 lgGate(vec2 p, float t, float f, float beat, float slot) {
    float stage = smoothstep(.24 + .071 * slot, .90, f);
    float open = beat < 0. ? stage : 1. - smoothstep(.82,1.,f);
    float pulse = beat < 0. ? 0. : exp(-fract(beat) * 5.);
    float s = abs(p.x), y = p.y;
    float w = .10 + .39 * open + .025 * pulse;
    float u = s / w;
    float uv = sin(p.x * 21. + sin(y * 9. + t * 2.)) + .45 * sin(p.x * 39. - t * 7. + y * 14.);
    float eaves = -.69 + .32 * u - .17 * u * u - .075 * smoothstep(1.14,1.5,u);
    float frame = max(s - w, max(eaves - y, y - .66));
    float light = clamp(.58 + .31 * y + .09 * uv + .28 * pulse, 0., 1.);
    vec4 c = vec4(0.);
    c = lgPaint(c, LEGION_JADE, exp(-abs(frame) * 10.) * .42);
    float shade = lgInside(frame);
    vec3 fire = mix(vec3(.09,.011,.052),vec3(1.,.22,.008),light);
    fire = mix(fire, LEGION_HOT, smoothstep(.65,1.,light));
    c = lgPaint(c, fire, shade * (beat < 0. ? .86 : .38));
    vec2 army = vec2(p.x, y - .14 - .04 * uv);
    float behind = lgGuard(army * 1.42 + vec2(.11, .3), t, .02);
    float front = lgGuard(army, t, .03);
    c = lgPaint(c, vec3(.23,.03,.059), behind * shade * .52);
    c = lgPaint(c, LEGION_INK, front * shade * (beat < 0. ? .94 : .35));
    float axis = s - w;
    float shadeY = .45 + .30 * cos(y * 9. + 1.8 * t);
    // 柱脚与斗拱略宽，外侧是有内焰的青玉焊缝。
    float socket = .047 * step(.435,abs(y - .05));
    float posts = max(abs(axis) - .042 - socket, abs(y - .045) - .62);
    c = lgPaint(c, LEGION_INK, lgInside(posts));
    c = lgGilt(c, posts, .017, shadeY);
    c = lgPaint(c, mix(LEGION_JADE, LEGION_HOT, pulse), lgInside(abs(axis) - .013) * lgInside(posts));
    // 翘角挑檐与齿轮门钉。
    float roof = max(abs(y - eaves) - .088, u - 1.49);
    c = lgPaint(c, vec3(.48,.028,.042), lgInside(roof));
    c = lgGilt(c, roof, .021, .83 - .32 * u);
    c = lgPaint(c, LEGION_GOLD, lgInside(roof) * lgInside(abs(fract(u * 4.) - .5) - .064) * .75);
    vec2 gem = vec2(p.x, y + .614);
    float gear = length(gem) - .127 - .024 * step(.0,cos(8.*atan(gem.y,gem.x+.00001)));
    c = lgPaint(c, LEGION_INK, lgInside(gear));
    c = lgGilt(c, gear, .018, .78);
    c = lgPaint(c, LEGION_JADE, lgInside(length(gem) - .069));
    c = lgPaint(c, LEGION_HOT, exp(-length(gem) * 20.) + pulse * .72 * exp(-abs(y + .614)*34.));
    // 光沿门槛迸出；中部淡出，让正在走出的真实兵列可读。
    float sill = y - .635 + .02 * uv;
    float ground = max(0.,1. - u * .58) * exp(-abs(sill) * 11.);
    c = lgPaint(c, LEGION_GOLD, ground * 1.42);
    c = lgPaint(c, LEGION_HOT, exp(-abs(sill)*48.) * (1.-smoothstep(.8,1.5,u)));
    c = lgPaint(c, LEGION_HOT, lgSparks(p,t + slot,13.) * (.65 + .45 * pulse));
    // 每排出兵的炉火纵向劈开军阵，不遮盖已经冲出门的实体。
    float burst = exp(-abs(.84 * y - .38 + .22 * sin(u * 11. + t * 12.)) * 3.2);
    c = lgPaint(c, LEGION_HOT, burst * pulse * .86 * shade);
    return c * smoothstep(.0,.22,open) * (1. - smoothstep(.86,.99,max(abs(y),s)));
}

// 军令沿实际出兵方向飞驰。用两面起伏的红绸、镶金边和尾迹表现传令过程。
vec4 lgPennant(vec2 uv, vec4 data, float t) {
    float slot = data.z;
    float x = uv.x;
    float a = 8. * x - t * 5. + slot * 1.97;
    float tail = sin(x * 3.141593);
    float wind = sin(a) * .26 + .11 * cos(1.7*a + x * 3.);
    float y = 2. * uv.y - 1. - wind * tail;
    float k = data.y < 0. ? smoothstep(.05 + slot * .07, .73, data.x) : 1.;
    float tip = (k - x) * data.w;
    float width = (.12 + .08 * cos(a + .5)) * tail;
    vec4 c = vec4(0.);
    float d = abs(y) - width;
    c = lgPaint(c, mix(vec3(.38,0.,.03),vec3(.98,.16,.045),.5+.5*sin(a)),lgInside(d) * .88);
    c = lgPaint(c, LEGION_GOLD, lgInside(abs(d)-.026));
    float strand = abs(y - .32 * sin(a + 1.) * tail);
    c = lgPaint(c, LEGION_JADE, exp(-strand * 16.) * (.6 + .4*cos(a)));
    c = lgPaint(c, LEGION_HOT, exp(-abs(tip)*8. - abs(y)*6.));
    float rush = fract(1.6 * t + .31 * slot);
    float flare = abs((rush - x) * data.w);
    c = lgPaint(c, LEGION_HOT, exp(-4. * flare - 8. * abs(y)) + .45 * exp(-flare * 14. - abs(y)*2.));
    return c * smoothstep(-.015,.12,tip) * smoothstep(.0,.45,tail);
}

// 热甲余温：脚边流动的炉渣、随步态铺开的暗红热浪和溅出的白炽金属屑。
vec4 lgHotSteel(vec2 p, float t, float heat) {
    float x = p.x;
    float y = p.y - .44;
    float warp = sin(x * 10. - t * 6. + sin(x * 14. + y * 4. + t * 3.));
    float bed = length(vec2(x * .96, y * 3.7)) - .57;
    float taper = (1. - smoothstep(.42,.94,abs(x))) * (1. - smoothstep(.63,.95,abs(p.y)));
    float f = y + .08 * sin(x * 6. - t * 4.) + .11 * warp;
    vec4 c = lgPaint(vec4(0.), vec3(.69,.07,.01), .57 * exp(-abs(bed)*3.));
    c = lgPaint(c, vec3(1.,.32,.025), exp(-abs(f) * 5.) * (.72 + .25*warp));
    c = lgPaint(c, LEGION_HOT, exp(-abs(bed)*16.) * smoothstep(-.05,.13,y));
    c = lgPaint(c, LEGION_GOLD, lgSparks(p + vec2(.085*y,.19),t * 1.68,10.));
    c = lgPaint(c, LEGION_HOT, lgSparks(p - vec2(.22*y,.04),t + .32,12.));
    return c * taper * smoothstep(.0,.85,heat);
}

// 锁定格下方的危险区。锤击黄黑斜纹从两端合拢，火焰热流从右向左推进。
vec4 lgHazard(vec2 p, float t, float fill, bool flame) {
    vec2 q = vec2(p.x, p.y * 1.35);
    float d = max(abs(q.x) - .91 + .07 * abs(q.y), abs(q.y) - .48 + .11 * q.x * q.x);
    float flare = fill * fill;
    float groove = sin((q.x + .21 * q.y) * (flame ? 29. : 16.));
    float stream = .5 + .5 * sin(p.x * 18. + t * 9. + 1.93 * sin(p.x * 11. + p.y * 8. - t * 4.));
    float amount = flame ? (1. - p.x) * .5 : 1. - abs(p.x);
    float live = 1. - smoothstep(fill - .07, fill + .07, amount);
    vec3 color = flame ? mix(vec3(.94,.07,.01), LEGION_HOT, stream * .82) : LEGION_GOLD * (.73 + .27 * p.y);
    vec4 c = lgPaint(vec4(0.),vec3(1.,.18,.01), exp(-abs(d)*6.) * .86);
    c = lgPaint(c, LEGION_INK, lgInside(d) * .89);
    c = lgPaint(c, color, lgInside(d + .06) * smoothstep(-.25,.23,groove) * (.21 + .74 * live));
    c = lgPaint(c, LEGION_HOT, lgInside(abs(d) - .04) * (.56 + flare * .44));
    c = lgPaint(c, LEGION_GOLD, exp(-abs(amount - fill)*30.) * lgInside(d));
    c = lgPaint(c, LEGION_HOT, lgSparks(p,t,flame ? 23. : 10.) * flare);
    return c * (1. - smoothstep(.89,1.,max(abs(p.x), abs(p.y))));
}

vec4 legionEffect(vec2 uv, vec4 data, float t, int kind) {
    vec2 p = uv * 2. - 1.;
    float f = data.x, beat = data.y;
    if (kind == 20) return lgHotSteel(p,t,f);
    if (kind >= 21) return lgHazard(p,t,f,kind == 22);
    float reveal = beat < 0. ? smoothstep(0., .21, f) : 1. - smoothstep(.77, 1., f);
    if (kind == 17) return lgMandate(p, t, f, beat) * reveal;
    if (kind == 18) return lgGate(p, t, f, beat, data.z);
    return lgPennant(uv, data, t) * reveal;
}
