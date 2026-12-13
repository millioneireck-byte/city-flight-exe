$ErrorActionPreference = "Stop"
$port = 8765
$wwwDir = Join-Path $PSScriptRoot "www"

$listener = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Loopback, $port)
try {
    $listener.Start()
} catch {
    Write-Host "CityFlight3D server is already running on port $port."
    exit 0
}

Write-Host "==============================================="
Write-Host "  City Flight 3D Local App Server is RUNNING!"
Write-Host "  Keep this window open while playing."
Write-Host "  Close this window when you finish playing."
Write-Host "==============================================="

$mime = @{
    ".html" = "text/html; charset=utf-8"
    ".js"   = "application/javascript; charset=utf-8"
    ".css"  = "text/css; charset=utf-8"
    ".json" = "application/json; charset=utf-8"
    ".png"  = "image/png"
    ".ico"  = "image/x-icon"
}

try {
    while ($true) {
        $client = $listener.AcceptTcpClient()
        try {
            $stream = $client.GetStream()
            $reader = New-Object System.IO.StreamReader($stream, [System.Text.Encoding]::ASCII, $false, 1024, $true)
            $reqLine = $reader.ReadLine()
            if (-not $reqLine) { continue }
            $parts = $reqLine.Split(" ")
            $rawPath = if ($parts.Length -ge 2) { $parts[1].Split("?")[0] } else { "/" }
            if ($rawPath -eq "/") { $rawPath = "/index.html" }
            $relPath = $rawPath.TrimStart("/").Replace("/", "\")
            if ($relPath.Contains("..")) { $relPath = "index.html" }
            $fullPath = Join-Path $wwwDir $relPath

            if (Test-Path $fullPath -PathType Leaf) {
                $bytes = [System.IO.File]::ReadAllBytes($fullPath)
                $ext = [System.IO.Path]::GetExtension($fullPath).ToLower()
                $ctype = if ($mime.ContainsKey($ext)) { $mime[$ext] } else { "application/octet-stream" }
                $header = "HTTP/1.1 200 OK`r`nContent-Type: $ctype`r`nContent-Length: $($bytes.Length)`r`nConnection: close`r`n`r`n"
                $hBytes = [System.Text.Encoding]::ASCII.GetBytes($header)
                $stream.Write($hBytes, 0, $hBytes.Length)
                $stream.Write($bytes, 0, $bytes.Length)
            } else {
                $body = [System.Text.Encoding]::ASCII.GetBytes("Not Found")
                $header = "HTTP/1.1 404 Not Found`r`nContent-Length: $($body.Length)`r`nConnection: close`r`n`r`n"
                $hBytes = [System.Text.Encoding]::ASCII.GetBytes($header)
                $stream.Write($hBytes, 0, $hBytes.Length)
                $stream.Write($body, 0, $body.Length)
            }
            $stream.Flush()
        } catch {
        } finally {
            $client.Close()
        }
    }
} finally {
    $listener.Stop()
}
