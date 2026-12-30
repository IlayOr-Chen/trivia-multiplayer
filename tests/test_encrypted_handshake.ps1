<#
.SYNOPSIS
    End-to-end cryptographic interoperability test verifying the v5.0.1 hybrid
    RSA-2048-OAEP-SHA256 + AES-256-CBC handshake between the C++ Windows CNG server
    and .NET System.Security.Cryptography.
.PARAMETER ServerPath
    Path to the compiled Trivia.exe server binary.
#>
param(
    [string]$ServerPath = "Trivia\x64\Debug\Trivia.exe"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $ServerPath)) {
    throw "Server executable not found at: $ServerPath"
}

$tempDir = Join-Path ([System.IO.Path]::GetTempPath()) ("trivia_crypto_test_" + [Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $tempDir | Out-Null

$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = (Resolve-Path $ServerPath).Path
$psi.WorkingDirectory = $tempDir
$psi.RedirectStandardInput = $true
$psi.RedirectStandardOutput = $true
$psi.RedirectStandardError = $true
$psi.UseShellExecute = $false
$proc = [System.Diagnostics.Process]::Start($psi)

<#
.SYNOPSIS
    Frames and writes one binary protocol packet ([1B opcode][4B big-endian length][payload]).
.PARAMETER stream
    Connected TCP NetworkStream.
.PARAMETER code
    1-byte protocol request opcode.
.PARAMETER payload
    Raw payload byte array (JSON or encrypted ciphertext).
#>
function Send-Frame($stream, [byte]$code, [byte[]]$payload) {
    $len = $payload.Length
    $frame = New-Object byte[] (5 + $len)
    $frame[0] = $code
    $frame[1] = [byte](($len -shr 24) -band 0xFF)
    $frame[2] = [byte](($len -shr 16) -band 0xFF)
    $frame[3] = [byte](($len -shr 8) -band 0xFF)
    $frame[4] = [byte]($len -band 0xFF)
    if ($len -gt 0) { [Array]::Copy($payload, 0, $frame, 5, $len) }
    $stream.Write($frame, 0, $frame.Length)
    $stream.Flush()
}

<#
.SYNOPSIS
    Reads an exact byte count from a TCP NetworkStream across fragmented reads.
.PARAMETER stream
    Connected TCP NetworkStream.
.PARAMETER count
    Exact number of bytes required.
.OUTPUTS
    Byte array of length $count.
#>
function Read-Exact($stream, [int]$count) {
    $buf = New-Object byte[] $count
    $read = 0
    while ($read -lt $count) {
        $n = $stream.Read($buf, $read, $count - $read)
        if ($n -le 0) { throw "Unexpected EOF while reading from server." }
        $read += $n
    }
    return ,$buf
}

<#
.SYNOPSIS
    Reads one complete framed binary response packet from the server.
.PARAMETER stream
    Connected TCP NetworkStream.
.OUTPUTS
    Hashtable with keys Code (int) and Body (byte[]).
#>
function Recv-Frame($stream) {
    $hdr = Read-Exact $stream 5
    $code = [int]$hdr[0]
    # Cast each byte to [int] before shifting because Windows PowerShell 5.1 does not widen [byte] on -shl.
    $len = (([int]$hdr[1]) -shl 24) -bor (([int]$hdr[2]) -shl 16) -bor (([int]$hdr[3]) -shl 8) -bor ([int]$hdr[4])
    $body = if ($len -gt 0) { Read-Exact $stream $len } else { [byte[]]@() }
    return @{ Code = $code; Body = $body }
}

<#
.SYNOPSIS
    Encrypts plaintext bytes using AES-256-CBC (PKCS#7) with a random prepended 16-byte IV.
.PARAMETER key
    32-byte AES-256 symmetric key.
.PARAMETER plain
    Plaintext byte array.
.OUTPUTS
    Byte array formatted as [16B IV][ciphertext].
#>
function Aes-Encrypt($key, [byte[]]$plain) {
    $aes = [System.Security.Cryptography.Aes]::Create()
    $aes.KeySize = 256
    $aes.Mode = [System.Security.Cryptography.CipherMode]::CBC
    $aes.Padding = [System.Security.Cryptography.PaddingMode]::PKCS7
    $aes.Key = $key
    $aes.GenerateIV()

    $ms = New-Object System.IO.MemoryStream
    $ms.Write($aes.IV, 0, 16)
    $cs = New-Object System.Security.Cryptography.CryptoStream($ms, $aes.CreateEncryptor(), [System.Security.Cryptography.CryptoStreamMode]::Write)
    $cs.Write($plain, 0, $plain.Length)
    $cs.FlushFinalBlock()
    $cs.Dispose()

    $res = $ms.ToArray()
    $ms.Dispose()
    $aes.Dispose()
    return ,$res
}

<#
.SYNOPSIS
    Decrypts an [16B IV][ciphertext] buffer produced by the C++ CNG AES-256-CBC server.
.PARAMETER key
    32-byte AES-256 symmetric key.
.PARAMETER cipher
    Encrypted byte array starting with a 16-byte IV.
.OUTPUTS
    Decrypted plaintext byte array.
#>
function Aes-Decrypt($key, [byte[]]$cipher) {
    $iv = New-Object byte[] 16
    [Array]::Copy($cipher, 0, $iv, 0, 16)

    $aes = [System.Security.Cryptography.Aes]::Create()
    $aes.KeySize = 256
    $aes.Mode = [System.Security.Cryptography.CipherMode]::CBC
    $aes.Padding = [System.Security.Cryptography.PaddingMode]::PKCS7
    $aes.Key = $key
    $aes.IV = $iv

    $inMs = New-Object System.IO.MemoryStream($cipher, 16, ($cipher.Length - 16))
    $cs = New-Object System.Security.Cryptography.CryptoStream($inMs, $aes.CreateDecryptor(), [System.Security.Cryptography.CryptoStreamMode]::Read)
    $outMs = New-Object System.IO.MemoryStream
    $cs.CopyTo($outMs)
    $cs.Dispose()
    $inMs.Dispose()

    $res = $outMs.ToArray()
    $outMs.Dispose()
    $aes.Dispose()
    return ,$res
}

try {
    # Poll port 5732 up to 5 seconds until the server finishes RSA key generation and listen().
    $deadline = (Get-Date).AddSeconds(5)
    $tcp = $null
    while ((Get-Date) -lt $deadline) {
        try {
            $tcp = New-Object System.Net.Sockets.TcpClient("127.0.0.1", 5732)
            break
        } catch {
            Start-Sleep -Milliseconds 150
        }
    }
    if ($null -eq $tcp) {
        throw "Trivia server did not start listening on port 5732 within 5 seconds."
    }
    $stream = $tcp.GetStream()

    # 1. Request RSA-2048 public key from C++ server
    Send-Frame $stream 5 ([byte[]]@())
    $r1 = Recv-Frame $stream
    if ($r1.Code -ne 6) { throw "Expected KEY_EXCHANGE_RESPONSE (6), got $($r1.Code)" }
    $pubJson = [System.Text.Encoding]::UTF8.GetString($r1.Body) | ConvertFrom-Json
    Write-Output "[PASS] Received server RSA public key ($($pubJson.algorithm))"

    # 2. Generate 256-bit AES session key and encrypt it with the server's RSA-OAEP-SHA256 public key
    $aesKey = New-Object byte[] 32
    [System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($aesKey)
    $rsa = New-Object System.Security.Cryptography.RSACng
    $rsaParams = New-Object System.Security.Cryptography.RSAParameters
    $rsaParams.Modulus = [Convert]::FromBase64String($pubJson.modulus)
    $rsaParams.Exponent = [Convert]::FromBase64String($pubJson.exponent)
    $rsa.ImportParameters($rsaParams)
    $encKey = $rsa.Encrypt($aesKey, [System.Security.Cryptography.RSAEncryptionPadding]::OaepSHA256)
    $rsa.Dispose()

    $keyPayload = [System.Text.Encoding]::UTF8.GetBytes((@{ encryptedKey = [Convert]::ToBase64String($encKey) } | ConvertTo-Json -Compress))
    Send-Frame $stream 7 $keyPayload
    $r2 = Recv-Frame $stream
    if ($r2.Code -ne 8) { throw "Expected SESSION_KEY_ACK (8), got $($r2.Code)" }
    Write-Output "[PASS] Hybrid RSA-2048 -> AES-256-CBC session established"

    # 3. Verify encrypted Signup, Login, and empty-payload GetRooms round-trips
    $signupEnc = Aes-Encrypt $aesKey ([System.Text.Encoding]::UTF8.GetBytes('{"username":"enc_user","password":"Password1!","email":"enc@test.com"}'))
    Send-Frame $stream 150 $signupEnc
    $r3 = Recv-Frame $stream
    $r3Plain = [System.Text.Encoding]::UTF8.GetString((Aes-Decrypt $aesKey $r3.Body))
    if ($r3.Code -ne 151) { throw "Encrypted Signup failed: $r3Plain" }
    Write-Output "[PASS] Encrypted Signup succeeded: $r3Plain"

    $loginEnc = Aes-Encrypt $aesKey ([System.Text.Encoding]::UTF8.GetBytes('{"username":"enc_user","password":"Password1!"}'))
    Send-Frame $stream 200 $loginEnc
    $r4 = Recv-Frame $stream
    $r4Plain = [System.Text.Encoding]::UTF8.GetString((Aes-Decrypt $aesKey $r4.Body))
    if ($r4.Code -ne 201) { throw "Encrypted Login failed: $r4Plain" }
    Write-Output "[PASS] Encrypted Login succeeded: $r4Plain"

    Send-Frame $stream 20 ([byte[]]@())
    $r5 = Recv-Frame $stream
    $r5Plain = [System.Text.Encoding]::UTF8.GetString((Aes-Decrypt $aesKey $r5.Body))
    if ($r5.Code -ne 21) { throw "Encrypted GetRooms failed: $r5Plain" }
    Write-Output "[PASS] Encrypted GetRooms succeeded: $r5Plain"

    $tcp.Close()
    Write-Output "All encrypted handshake interoperability tests passed."
}
finally {
    if ($proc -and -not $proc.HasExited) {
        $proc.StandardInput.WriteLine("EXIT")
        $proc.StandardInput.Flush()
        if (-not $proc.WaitForExit(3000)) {
            $proc.Kill()
            $proc.WaitForExit(3000) | Out-Null
        }
    }
    if ($proc) { $proc.Dispose() }
    if (Test-Path $tempDir) {
        Remove-Item -Recurse -Force $tempDir -ErrorAction SilentlyContinue
    }
}
