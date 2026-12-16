#Requires -Version 7.4
param([Parameter(Mandatory)][string]$OutDir,
      [string]$GamePak=$env:DRG_STOCK_PAK,
      [string]$Repak=$env:REPAK_EXE,
      [string]$Library=$env:UASSETAPI_DLL)
$ErrorActionPreference='Stop'
if(!$GamePak){$GamePak='D:/Steam/steamapps/common/Deep Rock Galactic/FSD/Content/Paks/FSD-WindowsNoEditor.pak'}
if(!$Repak){$Repak='repak.exe'}
if(!$Library){throw 'Set UASSETAPI_DLL to UAssetAPI 1.1.0.'}
Add-Type -Path $Library
$source="$OutDir/original"
$null=New-Item -ItemType Directory -Path $source
$hash=@{
    uasset='924C7FBAE45B7BCD285FEF36C0B542DB043E3CA73CB865FADB567EDA248C8BA3'
    uexp='94627177EECD77E6C9235929E92F8B3E3D64EBC77E09E8E28280B8717646F48B'
}
foreach($ext in $hash.Keys){
    $file="BP_ShieldLinkComponent.$ext"
    & $Repak get $GamePak "FSD/Content/GameElements/KPI/Perks/$file" > "$source/$file"
    if($LASTEXITCODE -or (Get-FileHash "$source/$file").Hash -ne $hash[$ext]){throw "Review changed stock asset $file"}
}
$version=[UAssetAPI.UnrealTypes.EngineVersion]::VER_UE4_27
$a=[UAssetAPI.UAsset]::new("$source/BP_ShieldLinkComponent.uasset",$version)
$props=$a.Exports[3].Data
if($props[2].Name.ToString() -ne 'LongRangeAimRadiusStat' -or $props[4].Name.ToString() -ne 'LinkDistance'){throw 'Unexpected component layout'}
# Select the built-in fallback radius. The native range and eligibility checks remain intact.
$props[2].Value=[UAssetAPI.UnrealTypes.FPackageIndex]::new(0)
$radius=$props[4].Clone()
$radius.Name=[UAssetAPI.UnrealTypes.FName]::new($a,'LongRangeAimRadius')
$radius.Value=[float]300
$props.Insert(2,$radius)
$path="$OutDir/BP_ShieldLinkComponent.uasset"
$a.Write($path)
$check=[UAssetAPI.UAsset]::new($path,$version)
$data=$check.Exports[3].Data
if($data[2].Value -ne 300 -or $data[3].Value.Index -ne 0 -or $data[5].Value -ne 400 -or $data[6].Value.Index -ne -25){throw 'Invalid component'}
