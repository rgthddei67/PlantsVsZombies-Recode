param([Parameter(Mandatory=$true)][string]$OutputDir)
$ErrorActionPreference = 'Stop'

# 输出目录会复用。run.log 每次启动时截断，不能把上一次留下的 PNG 当作本次截图。
$status = Get-Content -LiteralPath (Join-Path $OutputDir 'status.json') -Raw -Encoding UTF8 | ConvertFrom-Json
if ($status.status -ne 'passed' -or $status.exitCode -ne 0) { throw "AutoTest did not pass in $OutputDir" }
$log = Get-Content -LiteralPath (Join-Path $OutputDir 'run.log') -Encoding UTF8
if ($log -notcontains "[f$($status.frame)] script finished OK") { throw "Incomplete AutoTest log in $OutputDir" }

Add-Type -AssemblyName System.Drawing
$gaps = 0..9 | ForEach-Object { 246 + 53 * $_ }

foreach ($name in 'empty', 'full', 'game', 'busy') {
    if (-not ($log -match "^\[f\d+\] capture ticket \d+ persisted: .*[/\\]$name\.png$")) {
        throw "No capture of $name.png in this run"
    }
    $image = [System.Drawing.Bitmap]::new((Resolve-Path -LiteralPath (Join-Path $OutputDir "$name.png")).Path)
    try {
        if ($image.Width -ne 1100 -or $image.Height -ne 600) { throw "Unexpected screenshot size in $name" }
        # 阳光数字和卡片都能独立绘制。只采样底板的太阳、两端木框和 11 张卡之间的空隙。
        $sun = $image.GetPixel(162, 21)
        if ($sun.R -lt 200 -or $sun.G -lt 180 -or $sun.B -gt 100) { throw "Missing sun icon in $name" }
        foreach ($x in (@(135, 780) + $gaps)) {
            $hits = 0
            foreach ($y in 35, 42, 48) {
                $wood = $image.GetPixel($x, $y)
                if ($wood.R -ge 80 -and $wood.R -gt 1.5 * $wood.G -and $wood.G -gt $wood.B) { ++$hits }
            }
            if ($hits -lt 2) { throw "Missing seed bank in $name at x=$x" }
        }
        Write-Output "$name OK"
    } finally {
        $image.Dispose()
    }
}
