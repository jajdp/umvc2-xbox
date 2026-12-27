# Arma y firma lo que se instala en la consola: paquetes\UltimateMarvelVsCapcom2_<versión>_x64.msix
#   empaquetar.ps1 -Version 1.0.0.0
#
# La versión tiene que subir en cada paquete nuevo: la consola no cambia uno por otro que lleve la misma, ni una más baja.
# No lleva nada de tus discos: esos van aparte, directos a la consola.
param(
    [Parameter(Mandatory)][ValidatePattern('^\d+\.\d+\.\d+\.\d+$')][string]$Version,
    # El certificado de firma: su asunto («CN=...») o su huella. Si solo tienes uno, no hace falta decirlo.
    [string]$Certificado
)
. (Join-Path $PSScriptRoot 'comun.ps1')
foreach ($uno in 'umvc2.exe', 'SDL3.dll') { Confirm-Ruta "$build\$uno" 'Ejecuta antes compilar.ps1.' }
Import-VisualStudio

# --- con qué se firma ------------------------------------------------------------------------------------------------
$mios = @(Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert | Where-Object { $_.HasPrivateKey -and $_.NotAfter -gt (Get-Date) })
if ($Certificado) { $mios = @($mios | Where-Object { $_.Subject -eq $Certificado -or $_.Thumbprint -eq $Certificado }) }
if ($mios.Count -eq 0) { throw 'No hay ningún certificado con el que firmar. La guía de instalación dice cómo se crea uno.' }
if ($mios.Count -gt 1) {
    $mios | ForEach-Object { Write-Host "   $($_.Subject)   $($_.Thumbprint)" }
    throw 'Hay varios certificados de firma: elige uno con -Certificado «CN=...» o con su huella.'
}
$cert = $mios[0]

# --- el montaje ------------------------------------------------------------------------------------------------------
[xml]$x = Get-Content -LiteralPath "$repo\package\Package.appxmanifest" -Raw -Encoding utf8
$x.Package.Identity.Version = $Version
$x.Package.Identity.Publisher = $cert.Subject
$nombre = "$($x.Package.Identity.Name)_${Version}_x64"
$montaje = Join-Path $paquetes "montaje\$nombre"
if (Test-Path -LiteralPath $montaje) { Remove-Item -LiteralPath $montaje -Recurse -Force }      # nada de la vez anterior
New-Item -ItemType Directory -Force "$montaje\Assets", "$montaje\licenses" | Out-Null
Copy-Item -LiteralPath "$build\umvc2.exe", "$build\SDL3.dll" -Destination $montaje

# Las imágenes: las tuyas, si las hay, y las que falten, dibujadas.
if (Test-Path -LiteralPath "$repo\package\Assets") { Copy-Item -Path "$repo\package\Assets\*.png" -Destination "$montaje\Assets" -Force }
Invoke-Paso 'empaquetar-1-imagenes' { & (Join-Path $PSScriptRoot 'imagenes.ps1') -Paquete $montaje }
# Alrededor de la pantalla de carga, su mismo color: así no se nota dónde acaba la imagen.
$x.Package.Applications.Application.VisualElements.SplashScreen.BackgroundColor = [IO.File]::ReadAllText("$registros\color-de-la-carga.txt").Trim()
$x.Save("$montaje\AppxManifest.xml")

# Las licencias de lo que lleva dentro.
Copy-Item -LiteralPath "$src\LICENSE" -Destination "$montaje\LICENSE.txt"
Copy-Item -LiteralPath "$src\ports\NOTICE.md" -Destination $montaje
$ext = "$src\ports\port\ext"
$licencias = [ordered]@{
    'SDL3' = "$sdl\LICENSE.txt"; 'dr_libs' = "$ext\dr_libs\LICENSE"; 'libchdr' = "$ext\libchdr\LICENSE.txt"
    'lzma' = "$ext\libchdr\deps\lzma-26.02\LICENSE"; 'miniz' = "$ext\libchdr\deps\miniz-3.1.2\LICENSE"
    'zstd' = "$ext\libchdr\deps\zstd-1.5.7\LICENSE"
}
foreach ($una in $licencias.Keys) { Copy-Item -LiteralPath $licencias[$una] -Destination "$montaje\licenses\$una.txt" }

# --- empaquetar y firmar ---------------------------------------------------------------------------------------------
$msix = Join-Path $paquetes "$nombre.msix"
Invoke-Paso 'empaquetar-2-paquete' { & makeappx pack /o /d $montaje /p $msix }
Invoke-Paso 'empaquetar-3-firma' { & signtool sign /fd SHA256 /sha1 $cert.Thumbprint $msix }
# Las bibliotecas de C++ de Microsoft, que el paquete pide aparte: vienen con Visual Studio.
$vclibs = Join-Path $env:ExtensionSdkDir 'Microsoft.VCLibs\14.0\Appx\Retail\x64\Microsoft.VCLibs.x64.14.00.appx'
Confirm-Ruta $vclibs 'Es la biblioteca que el paquete necesita, y tendría que venir con Visual Studio.'
Copy-Item -LiteralPath $vclibs -Destination $paquetes -Force
Write-Host ('listo: {0}  ({1:N1} MB), firmado por {2}' -f $msix, ((Get-Item -LiteralPath $msix).Length / 1MB), $cert.Subject) -ForegroundColor Green
Write-Host "       con lo que necesita al lado: $(Split-Path -Leaf $vclibs)" -ForegroundColor Green
