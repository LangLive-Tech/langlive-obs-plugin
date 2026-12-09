# Signs files with Authenticode, using the code-signing key on the SafeNet
# eToken plugged into the Windows runner, then verifies them. Called by
# package-windows-installer.ps1 -Sign for the plugin DLLs, and by Inno Setup
# (SignTool) for the installer and the uninstaller.
#
#   sign-files.ps1 <file> [<file> ...]
#
# Environment (CI variables):
#   WINDOWS_SIGN_PIN            the token's PIN (masked, protected: main and version tags only)
#   WINDOWS_SIGN_CERT_FILE      the certificate (.cer, public part only) on the runner
#   WINDOWS_SIGN_KEY_CONTAINER  the key's container on the token (p11#...; certutil -scinfo shows it)
#
# The PIN goes to the token's CSP in /kc, so no PIN dialog is shown: CI runs as
# SYSTEM in session 0, where nobody could answer one. RDP sessions cannot use
# the token (RDP redirects smart cards to the client). Never retry a failed
# signing: wrong PINs lock the token.

[CmdletBinding()]
param(
    [Parameter(Mandatory, ValueFromRemainingArguments)]
    [string[]] $Path
)

$ErrorActionPreference = 'Stop'

foreach ($Name in 'WINDOWS_SIGN_PIN', 'WINDOWS_SIGN_CERT_FILE', 'WINDOWS_SIGN_KEY_CONTAINER') {
    if (-not [Environment]::GetEnvironmentVariable($Name)) { throw "$Name is not set" }
}
if (-not (Test-Path $env:WINDOWS_SIGN_CERT_FILE)) { throw "Certificate not found: $env:WINDOWS_SIGN_CERT_FILE" }

# The newest Windows SDK's x64 signtool.
$SignTool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\signtool.exe" -ErrorAction SilentlyContinue |
    Where-Object { $_.Directory.Parent.Name -as [version] } |
    Sort-Object { [version] $_.Directory.Parent.Name } -Descending | Select-Object -First 1
if (-not $SignTool) { throw 'signtool.exe not found; install the Windows SDK' }

& $SignTool.FullName sign /f $env:WINDOWS_SIGN_CERT_FILE /csp 'eToken Base Cryptographic Provider' `
    /kc "[{{$env:WINDOWS_SIGN_PIN}}]=$env:WINDOWS_SIGN_KEY_CONTAINER" `
    /fd sha256 /tr http://timestamp.digicert.com /td sha256 $Path
if ($LASTEXITCODE -ne 0) { throw "signtool sign failed with exit code $LASTEXITCODE" }

& $SignTool.FullName verify /pa $Path
if ($LASTEXITCODE -ne 0) { throw "signtool verify failed with exit code $LASTEXITCODE" }
