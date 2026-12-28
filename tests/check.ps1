$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath (Resolve-Path -LiteralPath "$PSScriptRoot/..").Path
try {
    $cc='C:/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/Roslyn/csc.exe'
    $jp='../InazumaElevenSaveEditor-jp'
    $base=(Resolve-Path -LiteralPath "$PSScriptRoot").Path
    $out=Join-Path $base ('check-'+[guid]::NewGuid().ToString('N'))
    [void](New-Item -Path $out -ItemType Directory)
    try {
        Copy-Item -LiteralPath "$jp/InazumaElevenSaveEditor-jp.exe" -Destination $out
        python -B -X utf8 tests/check_model.py | Set-Content "$out/Check.cs" -Encoding utf8BOM
        if ($LASTEXITCODE -ne 0){throw 'check_model.py failed'}
        & $cc /nologo /checked- "/r:$out/InazumaElevenSaveEditor-jp.exe" "/out:$out/Check.exe" "$out/Check.cs"
        if ($LASTEXITCODE -ne 0){throw 'Test compilation failed'}
        & "$out/Check.exe" '../開発/セーブ/game.ie'
        if ($LASTEXITCODE -ne 0){throw 'Save regression test failed'}
    } finally {
        if ((Resolve-Path -LiteralPath $out).Path -eq $out -and (Split-Path $out -Parent) -eq $base) {
            foreach($file in 'Check.cs','Check.exe','InazumaElevenSaveEditor-jp.exe'){
                $path=Join-Path $out $file
                if(Test-Path -LiteralPath $path){Remove-Item -LiteralPath $path}
            }
            if(!(Get-ChildItem -Force -LiteralPath $out)){Remove-Item -LiteralPath $out}
        }
    }
} finally { Pop-Location }
