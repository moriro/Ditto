$ErrorActionPreference = 'Stop'
if ($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted') {
    throw 'Run only on a fresh hosted runner.'
}
$setup = (Get-Item DittoSetup\Output\DittoSetup_*.exe).FullName
$zip = (Get-Item DittoSetup\Output\DittoPortable_*.zip).FullName
$install = Join-Path $env:RUNNER_TEMP 'Installed'
$portable = Join-Path $env:RUNNER_TEMP 'Portable'
Expand-Archive $zip $portable
$portable = Join-Path $portable Ditto
if (!(Test-Path "$portable\portable")) { throw 'Missing portable marker' }
$options = '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /TASKS="" /DIR="{0}"' -f $install
$process = Start-Process $setup -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if ($process.ExitCode -ne 0) { throw "Installer failed $($process.ExitCode)" }
if (Test-Path "$install\portable") { throw 'Unexpected portable marker' }
foreach ($file in 'Ditto.exe','ICU_Loader.dll','Addins\DittoUtil.dll','mfc140u.dll','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll','Language\Chinese Simplified.xml','LICENSE.txt') {
    if ((Get-FileHash "$install\$file").Hash -ne (Get-FileHash "$portable\$file").Hash) {
        throw "Different file $file"
    }
    Write-Host "Verified $file"
}
$process = Start-Process "$install\unins000.exe" -ArgumentList '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -WindowStyle Hidden -PassThru -Wait
if ($process.ExitCode -ne 0 -or (Test-Path "$install\Ditto.exe")) { throw 'Uninstall failed' }
Write-Host 'Setup installation, binary comparison and uninstall passed'

& "$PSScriptRoot\ShortcutDialog.ps1" -Portable $portable
