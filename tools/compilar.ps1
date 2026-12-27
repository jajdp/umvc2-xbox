# Compila la SDL3 de la consola y el juego: build\umvc2.exe y build\SDL3.dll
#   compilar.ps1
#   compilar.ps1 -Hilos 4      si el PC se queda sin memoria, o para que estorbe menos
#
# Si se corta, o si cambia algo, se repite y sigue por donde iba: solo compila lo que hace falta.
param([ValidateRange(1, 256)][int]$Hilos)
. (Join-Path $PSScriptRoot 'comun.ps1')
Confirm-Ruta "$src\.git\receta.txt" 'Falta UMVC2, o está a medias: ejecuta preparar.ps1.'
Confirm-Ruta "$sdl\.git\receta.txt" 'Falta la SDL3, o está a medias: ejecuta preparar.ps1.'
Confirm-Ruta "$gcc\bin\gcc.exe" 'Falta el GCC: ejecuta preparar.ps1.'
Confirm-Ruta "$llvm\bin\clang.exe" 'Falta el clang: ejecuta preparar.ps1.'
$python = Find-Python
Import-VisualStudio

# Uno por núcleo, salvo que no haya memoria para tantos: se cuenta medio GB para cada uno.
if (-not $Hilos) {
    $memoria = [int]((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
    $Hilos = [Math]::Max(1, [Math]::Min([Environment]::ProcessorCount, 2 * $memoria))
}
Write-Host "compilando con $Hilos a la vez" -ForegroundColor Cyan
Invoke-Paso 'compilar-1-sdl3' {
    & msbuild "$sdl\VisualC-WinRT\SDL-UWP.vcxproj" /nologo /v:minimal "/m:$Hilos" /p:Configuration=Release /p:Platform=x64 `
        /p:PlatformToolset=v143 "/p:WindowsTargetPlatformVersion=$($env:WindowsSDKVersion.TrimEnd('\'))"
}
Invoke-Paso 'compilar-2-juego' { & $python -X utf8 -u (Join-Path $PSScriptRoot 'construir.py') $raiz -j $Hilos }

# Un programa sin esa marca da un paquete que no se instala, y la consola no dice que sea por eso.
foreach ($uno in 'umvc2.exe', 'SDL3.dll') {
    Confirm-Ruta "$build\$uno" 'La compilación no lo ha dejado.'
    if (-not (& dumpbin /HEADERS "$build\$uno" | Select-String -Pattern 'App Container' -Quiet)) { throw "$build\$uno no es para la consola" }
}
Write-Host ('listo: {0}  ({1:N1} MB)' -f "$build\umvc2.exe", ((Get-Item -LiteralPath "$build\umvc2.exe").Length / 1MB)) -ForegroundColor Green
