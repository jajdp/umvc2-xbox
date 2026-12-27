# Trae UMVC2, la SDL3 para la Xbox y los dos compiladores, en las versiones con las que está probado, y pone los cambios de esta
# receta. Se puede repetir: lo que ya está se queda como está, y si la receta ha cambiado, pone los cambios nuevos. No baja nada
# del juego: los discos los pones tú, y van directos a la consola.
#
# ⚠ Lo que cambies a mano en src\ o en sdl3\ se pierde cuando la receta cambia.
. (Join-Path $PSScriptRoot 'comun.ps1')
if (-not (Get-Command git -EA SilentlyContinue)) { throw 'Falta Git: https://git-scm.com/downloads/win' }
[void](Find-Python)
$env:GIT_TERMINAL_PROMPT = '0'             # si una dirección ya no existe, que falle en vez de pedir una contraseña
$descargas = Join-Path $raiz 'descargas'

# Un archivo, comprobado por su SHA-256.
function Get-Archivo([string]$url, [string]$destino, [string]$huella) {
    if (-not (Test-Path -LiteralPath $destino)) {
        New-Item -ItemType Directory -Force (Split-Path -Parent $destino) | Out-Null
        & curl.exe --fail -sSL -o "$destino.parte" $url
        if ($LASTEXITCODE) { throw "No se ha podido bajar $url" }
        Move-Item -LiteralPath "$destino.parte" $destino -Force
    }
    $es = (Get-FileHash -LiteralPath $destino -Algorithm SHA256).Hash
    if ($es -ne $huella) { throw "$destino no es el archivo que se esperaba (SHA-256 $es): apártalo y repite." }
}

# Un compilador: su .zip, descomprimido en su sitio. $dentro es la única carpeta que trae. Se mueve al final: así, en su sitio
# solo hay carpetas terminadas.
function Get-Compilador([string]$nombre, [string]$destino, [string]$dentro, [string]$url, [string]$huella) {
    Write-Host "== $nombre" -ForegroundColor Cyan
    if (Test-Path -LiteralPath $destino) { Write-Host '   ya estaba'; return }
    $reloj = [Diagnostics.Stopwatch]::StartNew()
    Get-Archivo $url "$descargas\$nombre.zip" $huella
    New-Item -ItemType Directory -Force "$descargas\$nombre" | Out-Null
    & "$env:SystemRoot\System32\tar.exe" -xf "$descargas\$nombre.zip" -C "$descargas\$nombre"
    if ($LASTEXITCODE) { throw "No se ha podido descomprimir $nombre.zip" }
    foreach ($vez in 1..10) {                   # el antivirus puede tener abierto lo que se acaba de escribir
        try { Move-Item -LiteralPath "$descargas\$nombre\$dentro" $destino; break }
        catch { if ($vez -eq 10) { throw }; Start-Sleep -Seconds 3 }
    }
    Write-Host ('   bien, {0:N0} s' -f $reloj.Elapsed.TotalSeconds) -ForegroundColor Green
}

# Un proyecto de otros en un commit fijo, con sus finales de línea tal como los publica, y el parche de esta receta encima.
# $despues pone lo que no va en el parche.
function Get-Proyecto([string]$nombre, [string]$destino, [string]$url, [string]$version, [string]$parche, [string[]]$mas, [scriptblock]$despues) {
    $huellas = @($parche) + @($mas) | Where-Object { $_ } | ForEach-Object { (Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash }
    $receta = (@($version) + @($huellas)) -join ' '
    $marca = Join-Path $destino '.git\receta.txt'           # lo que lleva puesto; se escribe lo último
    if ((Test-Path -LiteralPath $marca) -and (Get-Content -LiteralPath $marca -Raw).Trim() -eq $receta) {
        Write-Host "== $nombre`n   ya estaba" -ForegroundColor Cyan; return
    }
    Invoke-Paso "preparar-$nombre" {
        if (-not (Test-Path -LiteralPath "$destino\.git")) { & git init -q $destino }
        & git -C $destino config core.autocrlf false
        & git -C $destino cat-file -e "$version^{commit}"
        if ($LASTEXITCODE) { & git -C $destino fetch -q --depth 1 $url $version }
        if ($LASTEXITCODE -eq 0) { & git -C $destino reset -q --hard $version }
        if ($LASTEXITCODE -eq 0) { & git -C $destino apply --index --whitespace=nowarn $parche }
    }
    if ($despues) { & $despues }
    Set-Content -LiteralPath $marca -Value $receta -Encoding ascii
}

$capa = @(Get-ChildItem -LiteralPath "$repo\x64" -Recurse -File | Sort-Object FullName | ForEach-Object { $_.FullName })
Get-Proyecto 'umvc2' $src 'https://github.com/djultra64/UMVC2' '0cdfe39c4912dcbaa6dd253d25eb16b20dcd4930' "$repo\patches\umvc2.patch" $capa {
    $copia = "$src\ports\port\x64"
    if (Test-Path -LiteralPath $copia) { Remove-Item -LiteralPath $copia -Recurse -Force }          # nada de la vez anterior
    Copy-Item -LiteralPath "$repo\x64" -Destination $copia -Recurse
}
Get-Proyecto 'sdl3' $sdl 'https://github.com/XboxEmulationHub/SDL3-UWP' 'ddd5d4f99a26ac95d4620ccf489c07fcf5f08636' "$repo\patches\sdl3-uwp.patch"

Get-Compilador 'gcc' $gcc 'mingw64' `
    'https://github.com/brechtsanders/winlibs_mingw/releases/download/16.2.0posix-23.1.3-14.0.0-ucrt-r3/winlibs-x86_64-posix-seh-gcc-16.2.0-mingw-w64ucrt-14.0.0-r3.zip' `
    '3C69305081E4A647144339A936244FCF7D3D9E558319E1AD7BE2CD2886D4B6A1'
Get-Compilador 'llvm' $llvm 'llvm-mingw-20260616-ucrt-x86_64' `
    'https://github.com/mstorsjo/llvm-mingw/releases/download/20260616/llvm-mingw-20260616-ucrt-x86_64.zip' `
    'B9B68A4D276E16FA25802AABA458E4638F64B3884C290AACCDC2D87083B6CA35'

Write-Host "todo listo en $raiz. La carpeta «descargas» ya no hace falta." -ForegroundColor Green
