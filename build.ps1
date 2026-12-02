<#
  Forest Encounters by nanidev - support the author: https://ko-fi.com/nanidev
  Packs the mod into build\@ForestEncounters using DayZ Tools' Addon Builder.
  Requirements: DayZ Tools (Steam) installed and the P: drive mounted (DayZ Tools > Mount Drive P:).
  Usage:  .\build.ps1
		  .\build.ps1 -DayZTools "D:\Steam\steamapps\common\DayZ Tools"
#>
param(
	[string]$DayZTools = "C:\Program Files (x86)\Steam\steamapps\common\DayZ Tools",
	[string]$PDrive = "P:\"
)

$ErrorActionPreference = "Stop"
$Name = "ForestEncounters"
$Source = $PSScriptRoot
$Stage = Join-Path $PDrive $Name
$ModOut = Join-Path $Source "build\@$Name"
$AddonsOut = Join-Path $ModOut "Addons"
$Temp = Join-Path $env:TEMP "$($Name)_build"
$AddonBuilder = Join-Path $DayZTools "Bin\AddonBuilder\AddonBuilder.exe"
$DSSign = Join-Path $DayZTools "Bin\DsUtils\DSSignFile.exe"
$KeyDir = Join-Path $env:USERPROFILE ".dayz-keys"
$PrivateKey = Join-Path $KeyDir "$Name.biprivatekey"

if (-not (Test-Path $PDrive)) { throw "Drive $PDrive is not mounted. Mount it from DayZ Tools first." }
if (-not (Test-Path $AddonBuilder)) { throw "AddonBuilder.exe not found at $AddonBuilder" }

New-Item -ItemType Directory -Path $AddonsOut -Force | Out-Null
# A signature only matches the PBO it was made for, so drop old ones; sign the new PBO afterwards (DSSignFile)
Get-ChildItem $AddonsOut -Filter *.bisign -ErrorAction SilentlyContinue | Remove-Item -Force

# Only config.cpp, scripts and data go into the PBO. The stage is cleared first so files left by older builds (or excluded now) are not packed.
if (Test-Path $Stage) { Remove-Item $Stage -Recurse -Force }
robocopy $Source $Stage /MIR /XD .git .github .vs .vscode build server images /XF *.md *.ps1 LICENSE .gitignore mod.cpp *.pbo /NFL /NDL /NJH /NJS | Out-Null

$ErrorActionPreference = "Continue" # AddonBuilder writes an informational line to stderr, which Stop would treat as an error
& $AddonBuilder $Stage $AddonsOut -packonly -clear "-temp=$Temp" "-prefix=$Name" | Out-Null
$ErrorActionPreference = "Stop"
if ($LASTEXITCODE -ne 0) { throw "AddonBuilder failed with exit code $LASTEXITCODE" }

Copy-Item (Join-Path $Source "mod.cpp") $ModOut -Force

# Sign with the mod's private key (kept outside the repo). Servers and clients only accept signed PBOs when the matching .bikey is installed.
if (-not (Test-Path $PrivateKey)) { throw "Signing key not found at $PrivateKey. Create it with DSCreateKey.exe." }
& $DSSign $PrivateKey (Join-Path $AddonsOut "$Name.pbo")
if ($LASTEXITCODE -ne 0) { throw "DSSignFile failed with exit code $LASTEXITCODE" }
if (-not (Get-ChildItem $AddonsOut -Filter "$Name.pbo.*.bisign")) { throw "No .bisign was produced for $Name.pbo" }

$KeysOut = Join-Path $ModOut "Keys"
New-Item -ItemType Directory -Path $KeysOut -Force | Out-Null
Copy-Item (Join-Path $KeyDir "$Name.bikey") $KeysOut -Force

Write-Host "Built $ModOut"
