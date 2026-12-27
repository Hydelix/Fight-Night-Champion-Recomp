$ErrorActionPreference='Stop'
$native=$PSScriptRoot
$out=Join-Path $native 'out/build/release'
$root=Join-Path $native 'out/portable-v0.1.0'
$dir=Join-Path $root 'FNC-Recomp'
if (Test-Path $root) {throw 'Existing staging folder'}
New-Item -ItemType Directory "$dir/assets","$dir/compiler/config","$dir/compiler/include/cpu","$dir/compiler/include/freestanding","$dir/licenses" | Out-Null
foreach ($f in 'FIGHTNIGHTCHAMPION.exe','dxcompiler.dll','dxil.dll','avcodec-62.dll','avutil-60.dll','swresample-6.dll','FFmpeg-LICENSE.txt') {
    Copy-Item -LiteralPath "$out/$f" -Destination $dir
}
foreach ($f in 'clang.exe','lld-link.exe','xex_recomp.exe','LLVM-LICENSE.txt','FIGHTNIGHTCHAMPION.lib','config/game.toml','config/game.stubs','config/game.overrides','include/cpu/ppc_context.h','include/cpu/ppc_ops.h','include/cpu/ppc_vmx.h','include/freestanding/cmath','include/freestanding/csetjmp','include/freestanding/cstdint','include/freestanding/cstring','include/freestanding/limits','include/freestanding/type_traits') {
    Copy-Item -LiteralPath "$out/compiler/$f" -Destination "$dir/compiler/$f"
}
foreach ($layout in Get-ChildItem "$out/compiler/xdk/*/layout.toml") {
    $dest=New-Item -ItemType Directory "$dir/compiler/xdk/$($layout.Directory.Name)" -Force
    Copy-Item -LiteralPath $layout.FullName -Destination $dest.FullName
}
Copy-Item "$native/sdk/THIRD_PARTY.txt","$native/sdk/LICENSE","$out/_deps/dxc-src/LICENSE-*.txt","$out/ZSTD-LICENSE.txt" "$dir/licenses"
Copy-Item "$native/config/rx580-profile.txt" "$dir/settings.toml"
$crt=(Get-ChildItem 'C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Redist/MSVC/*/x64/Microsoft.VC*.CRT/vcruntime140.dll' | Sort-Object FullName | Select-Object -Last 1).DirectoryName
foreach($f in 'msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll'){
    Copy-Item -LiteralPath "$crt/$f" -Destination $dir
    Copy-Item -LiteralPath "$crt/$f" -Destination "$dir/compiler"
}
Copy-Item -LiteralPath "${env:ProgramFiles(x86)}/Windows Kits/10/Redist/D3D/x64/d3dcompiler_47.dll" -Destination $dir
Copy-Item -LiteralPath "$PSScriptRoot/PLAY-FIRST.txt" -Destination "$dir/READ ME FIRST.txt"
Set-Content "$dir/assets/PUT YOUR GAME HERE.txt" 'Drop one Xbox 360 .zar file here, then open FIGHTNIGHTCHAMPION.exe. Extraction is automatic. Alternatively copy your full extracted game here with default.xex beside this note. See READ ME FIRST.txt one folder up.'
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($root,"$native/out/FNC-Recomp-v0.1.0-win64.zip",[IO.Compression.CompressionLevel]::Optimal,$false)
