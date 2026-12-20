$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $out = New-Item -ItemType Directory -Force -Path 'release'
    $name = 'FreeFlight-win-x64.zip'
    $zip = Join-Path $out.FullName $name
    $screenshot = 'evidence/multiplayer-4784m.jpg'
    $files = [ordered]@{
        'FreeFlight.exe' = 'dist/FreeFlight.exe'
        'README.md'      = 'README.md'
        $screenshot      = $screenshot
    }
    # Keep the executable at the top level and preserve the README image path.
    $stream = [IO.File]::Create($zip)
    try {
        $archive = [IO.Compression.ZipArchive]::new($stream, 'Create')
        try {
            foreach ($item in $files.GetEnumerator()) {
                $source = (Resolve-Path -LiteralPath $item.Value).Path
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $source, $item.Key)
            }
        } finally { $archive.Dispose() }
    } finally { $stream.Dispose() }

    $hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $name`n" | Set-Content -NoNewline -Encoding ascii -Path "$zip.sha256"
    Write-Output "Packaged $name ($hash)"
} finally { Pop-Location }
