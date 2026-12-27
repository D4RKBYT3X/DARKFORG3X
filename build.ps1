$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force dist\Lab | Out-Null
$csc="$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
& $csc /nologo /codepage:65001 /target:library /platform:x64 /optimize+ /out:dist\Darkforge.Core.dll src\Core.cs
if($LASTEXITCODE){throw 'Core'}
& $csc /nologo /codepage:65001 /platform:x64 /r:dist\Darkforge.Core.dll /out:dist\CoreChecks.exe src\CoreChecks.cs
if($LASTEXITCODE){throw 'Checks'}
.\dist\CoreChecks.exe
if($LASTEXITCODE){throw 'Budget'}
& $csc /nologo /codepage:65001 /r:dist\Darkforge.Core.dll /target:winexe /platform:x64 /optimize+ /win32icon:src\DF.ico /out:dist\DARKFORG3X.exe src\Forge.cs src\HeaderCheck.cs src\Imports.cs src\Vodka.cs
if($LASTEXITCODE){throw 'Launcher'}
& .\Lab\build.cmd
if($LASTEXITCODE){throw 'Lab'}
foreach($file in 'Renderer.exe','Renderer12.exe','Darkforge.Backend.dll','xmem.dll','d3d12_xs.dll'){Copy-Item "Lab\$file" dist\Lab -Force}
Copy-Item README.md dist -Force

