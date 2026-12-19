# 从透明装备图集生成实际骨架所需的分件。先在实机确认握点与破损阶段，再用 -UpdateLock 固定输出。
param([switch]$UpdateLock)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot
$resources = Join-Path $root 'build\clang-release\resources'
$dest = Join-Path $resources 'image\reanim'
$atlasFile = Join-Path $PSScriptRoot 'assets\workshop_elites.png'
$hoodFile = Join-Path $PSScriptRoot 'assets\workshop_forklift_hood.png'
$marshalFile = Join-Path $PSScriptRoot 'assets\workshop_marshal.png'
$damageFile = Join-Path $PSScriptRoot 'assets\workshop_marshal_wear.png'
$wearFile = Join-Path $PSScriptRoot 'assets\workshop_equipment_wear.png'
$lockFile = Join-Path $PSScriptRoot 'generate_workshop_elites.sha256.json'
$hashes = [ordered]@{}
$locked = if (!$UpdateLock) { Get-Content -LiteralPath $lockFile -Raw | ConvertFrom-Json }
function Confirm-WorkshopPartHash([string]$file) {
    $name = [IO.Path]::GetFileName($file)
    $hashes[$name] = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
    if (!$UpdateLock -and $locked.$name -ne $hashes[$name]) { throw "工坊分件或源文件已变化 $name" }
}
foreach ($file in @($atlasFile, $hoodFile, $marshalFile, $damageFile, $wearFile)) { Confirm-WorkshopPartHash $file }
foreach ($name in 'DoorZombie','NormalZombie','Zombie_gargantuar','Zombie_zamboni') {
    Confirm-WorkshopPartHash (Join-Path $resources "reanim\$name.reanim")
}
$atlas = [Drawing.Bitmap]::FromFile($atlasFile)
$hood = [Drawing.Bitmap]::FromFile($hoodFile)
$marshal = [Drawing.Bitmap]::FromFile($marshalFile)
$damage = [Drawing.Bitmap]::FromFile($damageFile)
$wear = [Drawing.Bitmap]::FromFile($wearFile)
function New-WorkshopLayer([int]$width, [int]$height) {
    return [Drawing.Bitmap]::new($width,$height,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
}
function New-WorkshopCanvas($image) {
    $g = [Drawing.Graphics]::FromImage($image)
    $g.SmoothingMode = 'AntiAlias'
    $g.InterpolationMode = 'HighQualityBicubic'
    $g.PixelOffsetMode = 'HighQuality'
    return $g
}
function Export-WorkshopPart($image, [string]$name, [int]$width, [int]$height) {
    $result = New-WorkshopLayer $width $height
    $g = New-WorkshopCanvas $result
    $g.DrawImage($image, [Drawing.Rectangle]::new(0,0,$width,$height))
    $g.Dispose()
    $path = Join-Path $dest "ws_$name.png"
    $result.Save($path, [Drawing.Imaging.ImageFormat]::Png)
    $result.Dispose()
    Confirm-WorkshopPartHash $path
}
# 只取当前格的透明边框，保留抗锯齿和原画内部的透明孔洞。
function Get-WorkshopTile([int]$x,[int]$y,[int]$w,[int]$h,$source=$atlas) {
    return $source.Clone([Drawing.Rectangle]::new($x,$y,$w,$h),[Drawing.Imaging.PixelFormat]::Format32bppArgb)
}
# 铆盾工戴与钢盾同色的护目帽，其余工人的黄色涂装不变。
function ConvertTo-WorkshopSteel($part) {
    $matrix = [Drawing.Imaging.ColorMatrix]::new()
    $matrix.Matrix00 = 0; $matrix.Matrix22 = 0
    $matrix.Matrix02 = 1; $matrix.Matrix20 = 1
    $attributes = [Drawing.Imaging.ImageAttributes]::new()
    $attributes.SetColorMatrix($matrix)
    $steel = New-WorkshopLayer $part.Width $part.Height
    $g = New-WorkshopCanvas $steel
    $g.DrawImage($part,[Drawing.Rectangle]::new(0,0,$part.Width,$part.Height),0,0,$part.Width,$part.Height,
        [Drawing.GraphicsUnit]::Pixel,$attributes)
    $attributes.Dispose(); $g.Dispose()
    return $steel
}
# 开炉按红热程度提亮，炉条的深色和原有缺口不被白色光斑抹去。
function Open-WorkshopFurnace($part) {
    for ($y=106; $y -lt 310; ++$y) {
        for ($x=65; $x -lt 288; ++$x) {
            $c=$part.GetPixel($x,$y)
            $heat=[Math]::Max(0,($c.R-$c.B-36)/190)
            if ($heat -le 0) { continue }
            $part.SetPixel($x,$y,[Drawing.Color]::FromArgb($c.A,
                [Math]::Min(255.0,$c.R+75*$heat),[Math]::Min(255.0,$c.G+150*$heat),
                [Math]::Min(255.0,$c.B+69*$heat)))
        }
    }
}
# 断头一定已进入重伤。中心仍取头轨+(36,24)，放宽四周透明边距以容纳盔缨。
function Export-WorkshopHead([string]$role,[string]$part,[int]$x,[int]$y) {
    $canvas=New-WorkshopLayer 152 152
    $g=New-WorkshopCanvas $canvas
    foreach ($layer in @(@('Zombie_head',40,52), @('Zombie_jaw',49,92), @('Zombie_hair',35,49), @("ws_$part",(40+$x),(52+$y)))) {
        $file=Join-Path $dest ($layer[0]+'.png')
        Confirm-WorkshopPartHash $file
        $bitmap=[Drawing.Bitmap]::FromFile($file)
        $g.DrawImageUnscaled($bitmap,[int]$layer[1],[int]$layer[2])
        $bitmap.Dispose()
    }
    $g.Dispose()
    foreach ($suffix in '', '_right') {
        if ($suffix) { $canvas.RotateFlip([Drawing.RotateFlipType]::RotateNoneFlipX) }
        $path=Join-Path $resources ("particles\Workshop"+$role+"HeadOff"+$suffix+".png")
        $canvas.Save($path,[Drawing.Imaging.ImageFormat]::Png)
        Confirm-WorkshopPartHash $path
    }
    $canvas.Dispose()
}
function Add-WorkshopLight($image, [int]$x,[int]$y,[int]$radius) {
    $g = New-WorkshopCanvas $image
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddEllipse(($x-$radius),($y-$radius),($radius*2),($radius*2))
    $brush = [Drawing.Drawing2D.PathGradientBrush]::new($path)
    $brush.CenterColor = [Drawing.Color]::FromArgb(255,255,255,212)
    $brush.SurroundColors = @([Drawing.Color]::FromArgb(0,255,71,9))
    $g.FillPath($brush,$path)
    $brush.Dispose(); $path.Dispose(); $g.Dispose()
}
# 两级开裂保留板件外轮廓，避免换图时握点漂移。路径坐标为母图宽高的千分比。
function Add-WorkshopCrack($image, [int[]]$coords) {
    $g = New-WorkshopCanvas $image
    $vertices = for ($i=0; $i -lt $coords.Length; $i+=2) {
        [Drawing.PointF]::new($coords[$i]*$image.Width/1000,$coords[$i+1]*$image.Height/1000)
    }
    $width = [Math]::Min($image.Width,$image.Height) * .044
    $shadow = [Drawing.Pen]::new([Drawing.Color]::FromArgb(245,31,21,18), $width)
    $shine = [Drawing.Pen]::new([Drawing.Color]::FromArgb(235,255,222,152), $width*.45)
    $g.TranslateTransform($width*.5,$width*.75)
    $g.DrawLines($shine,[Drawing.PointF[]]$vertices)
    $g.ResetTransform()
    $g.DrawLines($shadow,[Drawing.PointF[]]$vertices)
    $shadow.Dispose(); $shine.Dispose(); $g.Dispose()
}
try {
    $shield = Get-WorkshopTile 110 9 200 407
    Export-WorkshopPart $shield rivet_1 66 123
    Add-WorkshopCrack $shield @(70,460,290,539,255,584,554,600,505,716,745,787)
    Add-WorkshopCrack $shield @(554,600,698,560,797,598)
    Export-WorkshopPart $shield rivet_2 66 123
    Add-WorkshopCrack $shield @(820,201,594,266,630,410,455,389,290,539)
    Add-WorkshopCrack $shield @(164,839,375,801,324,753,505,716)
    Export-WorkshopPart $shield rivet_3 66 123
    $shield.Dispose()
    $tool = Get-WorkshopTile 406 78 407 285
    Export-WorkshopPart $tool cutter 68 48
    Add-WorkshopLight $tool 338 52 80
    Export-WorkshopPart $tool cutter_lit 68 48
    $tool.Dispose()
    # 原柄向右下倾斜，穿过巨人握拳处。旋转发生在母图上，保留原轨道轴心。
    $tool = Get-WorkshopTile 820 76 434 280
    $hammer = New-WorkshopLayer 692 336
    $g = New-WorkshopCanvas $hammer
    $g.TranslateTransform(97,110)
    $g.RotateTransform(16.5)
    $g.DrawImage($tool,[Drawing.Rectangle]::new(-100,-112,711,224))
    $g.Dispose()
    Export-WorkshopPart $hammer hammer 173 84
    $hammer.Dispose(); $tool.Dispose()
    $lift = Get-WorkshopTile 429 426 368 400
    Export-WorkshopPart $lift forks 170 185
    $lift.Dispose()
    $horn = Get-WorkshopTile 11 842 384 383
    Export-WorkshopPart $horn horn 60 60
    $horn.Dispose()
    # 统一三档的盔沿、下摆和炉底基准，缺块保留在原位置。
    foreach ($stage in 0,1,2) {
        $suffix = @('', '_2', '_3')[$stage]
        $x = 100 + 464*$stage
        $helmet = Get-WorkshopTile $x 13 392 256 $wear
        Export-WorkshopPart $helmet "hardhat$suffix" 64 43
        $blue = ConvertTo-WorkshopSteel $helmet
        Export-WorkshopPart $blue "rivet_cap$suffix" 64 43
        $helmet.Dispose(); $blue.Dispose()
        $cap = Get-WorkshopTile ($x-4) 287 378 310 $wear
        Export-WorkshopPart $cap "beacon$suffix" 64 55
        Add-WorkshopLight $cap 202 62 105
        Export-WorkshopPart $cap "beacon_lit$suffix" 64 55
        $cap.Dispose()
        $boiler = Get-WorkshopTile $x 615 375 374 $wear
        Export-WorkshopPart $boiler "furnace$suffix" 89 89
        Open-WorkshopFurnace $boiler
        Export-WorkshopPart $boiler "furnace_open$suffix" 89 89
        $boiler.Dispose()
        $sheet = if ($stage -gt 0) { $damage } else { $marshal }
        $dy = if ($stage -eq 2) { 620 } else { 0 }
        $helmet = Get-WorkshopTile 44 (41+$dy) 557 534 $sheet
        Export-WorkshopPart $helmet "crown$suffix" 83 70
        $cuirass = Get-WorkshopTile 652 (62+$dy) 569 523 $sheet
        Export-WorkshopPart $cuirass "cuirass$suffix" 65 63
        $helmet.Dispose(); $cuirass.Dispose()
    }
    $part = Get-WorkshopTile 45 659 569 570 $marshal
    Export-WorkshopPart $part standard 95 111
    $part.Dispose()
    $part = Get-WorkshopTile 635 690 596 510 $marshal
    Export-WorkshopPart $part fan 58 48
    $part.Dispose()
    Export-WorkshopHead Rivet rivet_cap_3 -7 -20
    Export-WorkshopHead Cutter hardhat_3 -7 -20
    Export-WorkshopHead Foreman beacon_3 -8 -34
    Export-WorkshopHead Marshal crown_3 -6 -47
    $flame = Get-WorkshopTile 808 900 436 246
    Export-WorkshopPart $flame flame 214 87
    $flame.Dispose()
    Export-WorkshopPart $hood hood_1 183 115
    Add-WorkshopCrack $hood @(270,180,460,300,386,372,483,507,335,526,296,720)
    Add-WorkshopCrack $hood @(482,507,660,649,695,611)
    Export-WorkshopPart $hood hood_2 183 115
    Add-WorkshopCrack $hood @(844,130,708,349,793,405,660,649,826,824)
    Add-WorkshopCrack $hood @(117,500,210,554,187,652,296,720,445,802)
    Export-WorkshopPart $hood hood_3 183 115
} finally {
    $atlas.Dispose(); $hood.Dispose(); $marshal.Dispose(); $damage.Dispose(); $wear.Dispose()
}
if ($UpdateLock) {
    [IO.File]::WriteAllText($lockFile, ($hashes | ConvertTo-Json) + [Environment]::NewLine, [Text.UTF8Encoding]::new($false))
}
Write-Output "工坊精英装备已生成并核对，共 $($hashes.Count) 项。"
