# TwinFrameXR: compila el plugin de la PS4. Licencia: GPL-3.0-only (LICENSE).
# Uso:  powershell -ExecutionPolicy Bypass -File build.ps1 -Partida
#   -Partida  Squadrons (psvr_probe): es la version probada en la consola
#   -Ac7      Ace Combat 7 (psvr_ac7)
#   -Farpoint Farpoint (psvr_farpoint), en pruebas
#   -Cadena   prueba corta de la cadena de imagen
#   sin nada  medidas internas (no hace falta para jugar)
# Rutas: config.local.env (ver config.ejemplo.env) o variables de entorno. Los tres plugins salen del mismo codigo (psvr_probe\source), cada uno en su carpeta de build; no se toca nada fuera.
param([switch]$Cadena, [switch]$Partida, [switch]$Ac7, [switch]$Farpoint)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path

$cfg = @{}; $f = Join-Path $root 'config.local.env'
if (Test-Path $f) { foreach ($l in Get-Content $f) { if ($l -match '^\s*([A-Z0-9_]+)\s*=\s*(.*?)\s*$') { $cfg[$Matches[1]] = $Matches[2] } } }
function Cfg($k) {
    $v = [Environment]::GetEnvironmentVariable($k); if (-not $v) { $v = $cfg[$k] }
    if (-not $v) { throw "Falta $k : ponlo en config.local.env (ver config.ejemplo.env)" }
    if (-not (Test-Path $v)) { throw "$k no existe: $v" }
    return (Resolve-Path $v).Path
}
$llvm = Cfg 'LLVM_BIN'; $oo = Cfg 'OO_PS4_TOOLCHAIN'; $sdk = Cfg 'GOLDHEN_SDK'
$env:OO_PS4_TOOLCHAIN = $oo   # create-fself lo exige
$clang = Join-Path $llvm 'clang.exe'; $lld = Join-Path $llvm 'ld.lld.exe'; $ar = Join-Path $llvm 'llvm-ar.exe'
function Run($exe, [string[]]$a) { & $exe @a; if ($LASTEXITCODE -ne 0) { throw "Fallo: $exe $($a -join ' ')" } }

if ($Ac7 -or $Farpoint) { $Partida = $true }
$name = if ($Farpoint) { 'psvr_farpoint' } elseif ($Ac7) { 'psvr_ac7' } else { 'psvr_probe' }; $interno = 'psvr_probe'; $out = Join-Path $root "build\$name"; $b = Join-Path $root 'build\sdk'
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory -Force $out, $b | Out-Null

# --- 1. SDK de GoldHEN, estatico (mismas opciones que su build_static.bat) ---
$lib = Join-Path $b 'libGoldHEN_Hook.a'
if (-not (Test-Path $lib)) {
    Write-Host '[+] Compilando libGoldHEN_Hook.a'
    $cf = @('--target=x86_64-pc-freebsd12-elf','-DORBIS=1','-D__ORBIS__=1','-DPS4=1','-DOO=1','-D__PS4__=1','-DOOPS4=1',
            '-D__OOPS4__=1','-D__BSD_VISIBLE=1','-D_BSD_SOURCE=1','-DDEBUG=0','-march=btver2','-mtune=btver2','-fPIC','-std=c11',
            '-isysroot', $oo, '-isystem', "$oo\include", "-I$sdk\include")
    $objs = @()
    foreach ($c in Get-ChildItem "$sdk\source\*.c") { $o = Join-Path $b ($c.BaseName + '.o'); Run $clang ($cf + @('-c', $c.FullName, '-o', $o)); $objs += $o }
    $crt = Join-Path $b 'crtprx.o'
    Run $clang @('-target','x86_64-pc-linux-gnu','-ffreestanding','-nostdlib','-fno-builtin','-fPIC','-isysroot',$oo,
                 '-isystem',"$oo\include","-I$sdk\include",'-c',"$sdk\crt\crtprx.c",'-o',$crt)
    Run $ar (@('--format=bsd','rcs',$lib) + $objs + @($crt))
}

# --- 2. Plugin ---
$defs = @('-D_BSD_SOURCE=1','-D__BSD_VISIBLE=1','-D__PS4__=1','-DOO=1','-D__OPENORBIS__=1','-D__OOPS4__=1','-D__FINAL__=1')
if ($Cadena -or $Partida) { $defs += '-DCADENA=1' }
if ($Partida) { $defs += '-DPARTIDA=1' }
if ($Ac7 -or $Farpoint) { $defs += '-DAC7=1' }
if ($Farpoint) { $defs += '-DFARPOINT=1' }
$cflags = @('--target=x86_64-pc-freebsd12-elf','-fPIC','-funwind-tables','-O2','-Wall','-Wextra','-Wno-unused-parameter','-Wno-missing-field-initializers',
            '-march=btver2','-mtune=btver2','-isysroot',$oo,'-isystem',"$oo\include","-I$sdk\include",'-Wno-c99-designator') + $defs
Write-Host '[+] Compilando y enlazando'
Run $clang ($cflags + @('-c', (Join-Path $root "psvr_probe\source\main.c"), '-o', "$out\main.o"))
Run $lld (@('-m','elf_x86_64','-pie','-e','_init','--script',"$oo\link.x",'--eh-frame-hdr',"-L$oo\lib","-L$b",
           "$out\main.o",'-lGoldHEN_Hook','-lkernel','-lc') + $(if ($Partida) { @('-lSceSystemService','-lSceLncUtil') } else { @() }) + @('-o',"$out\$interno.elf"))
# con nombres relativos: la herramienta guarda dentro del plugin la ruta que recibe
Push-Location $out; try { Run "$oo\bin\windows\create-fself.exe" @("-in=$interno.elf","-out=$interno.oelf","-lib=$interno.prx",'--paid','0x3800000000000011') } finally { Pop-Location }
if ($name -ne $interno) { Rename-Item "$out\$interno.prx" "$name.prx"; Rename-Item "$out\$interno.oelf" "$name.oelf" }
Write-Host "[+] Listo: $out\$name.prx"
Write-Host "    sha256 $((Get-FileHash "$out\$name.prx" -Algorithm SHA256).Hash.ToLower())"
