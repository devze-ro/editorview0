param(
    [string]$Editor0Dir = $env:EDITORVIEW0_EDITOR0_DIR,
    [string]$Ui0Dir = $env:EDITORVIEW0_UI0_DIR,
    [string]$Ground0Dir = $env:EDITORVIEW0_GROUND0_DIR
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

if (-not $Editor0Dir) {
    $Editor0Dir = Join-Path (Split-Path -Parent $root) 'editor0-ecr15b-physical-extraction'
}
if (-not $Ui0Dir) {
    $Ui0Dir = Join-Path $env:USERPROFILE 'workspace\projects\devze-ro\ui0'
}
if (-not $Ground0Dir) {
    $Ground0Dir = Join-Path (Split-Path -Parent $root) 'ground0-os-file-publish-no-replace-product-snapshot'
}

function Read-Trimmed([string]$Path) {
    return ([System.IO.File]::ReadAllText($Path)).Trim()
}

function Assert-Equal([string]$Actual, [string]$Expected, [string]$Label) {
    if ($Actual -ne $Expected) {
        throw "$Label mismatch: expected '$Expected', got '$Actual'"
    }
}

function Assert-Commit([string]$Path, [string]$Expected, [string]$Label) {
    if (-not (Test-Path -LiteralPath (Join-Path $Path '.git'))) {
        throw "$Label is not a Git worktree: $Path"
    }
    $actual = (& git -C $Path rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0) {
        throw "Could not read $Label HEAD at $Path"
    }
    Assert-Equal $actual $Expected "$Label commit"
}

$editor0Commit = Read-Trimmed (Join-Path $root 'vendor\editor0_dependency\COMMIT')
$ui0Commit = Read-Trimmed (Join-Path $root 'vendor\ui0_dependency\COMMIT')
$ground0Commit = Read-Trimmed (Join-Path $root 'vendor\ground0_dependency\COMMIT')

Assert-Commit $Editor0Dir $editor0Commit 'Editor0'
Assert-Commit $Ui0Dir $ui0Commit 'UI0'
Assert-Commit $Ground0Dir $ground0Commit 'ground0'
Assert-Equal (Read-Trimmed (Join-Path $root 'vendor\editor0_dependency\API_VERSION')) '1' 'Editor0 pin API'
Assert-Equal (Read-Trimmed (Join-Path $root 'vendor\ui0_dependency\API_VERSION')) '91' 'UI0 pin API'
Assert-Equal (Read-Trimmed (Join-Path $root 'vendor\ground0_dependency\TEXT_ENGINE_API_VERSION')) '1' 'Text Engine pin API'
Assert-Equal (Read-Trimmed (Join-Path $root 'vendor\ground0_dependency\PRESENTATION_ENGINE_API_VERSION')) '1' 'Presentation Engine pin API'
Assert-Equal (Read-Trimmed (Join-Path $Editor0Dir 'VERSION')) (Read-Trimmed (Join-Path $root 'vendor\editor0_dependency\VERSION')) 'Editor0 version'
Assert-Equal (Read-Trimmed (Join-Path $Ui0Dir 'VERSION')) (Read-Trimmed (Join-Path $root 'vendor\ui0_dependency\VERSION')) 'UI0 version'
Assert-Equal (Read-Trimmed (Join-Path $Ground0Dir 'VERSION')) (Read-Trimmed (Join-Path $root 'vendor\ground0_dependency\VERSION')) 'ground0 version'

$editor0Header = [System.IO.File]::ReadAllText((Join-Path $Editor0Dir 'code\editor0_version.h'))
$ui0Header = [System.IO.File]::ReadAllText((Join-Path $Ui0Dir 'code\ui0_version.h'))
if ($editor0Header -notmatch '#define\s+EDITOR0_API_VERSION\s+1\b') {
    throw 'Editor0 public header does not expose API 1'
}
if ($ui0Header -notmatch '#define\s+UI0_API_VERSION\s+91\b') {
    throw 'UI0 public header does not expose API 91'
}

$manifest = @(Get-Content -LiteralPath (Join-Path $root 'code\editorview0_manifest.txt') | Where-Object { $_.Trim() })
$expectedManifest = @('editorview/editorview_frame.c', 'editorview/editorview_document.c')
if ($manifest.Count -ne $expectedManifest.Count -or
    (Compare-Object $manifest $expectedManifest -SyncWindow 0)) {
    throw 'EditorView0 manifest must contain exactly its two owned source modules'
}
$copiedSources = Get-ChildItem -LiteralPath (Join-Path $root 'vendor') -Recurse -File |
    Where-Object { $_.Extension -in '.c', '.h' }
if ($copiedSources) {
    throw 'EditorView0 vendor metadata must not copy dependency source files'
}

Write-Host "EditorView0 dependency guard passed"
Write-Host "  Editor0: $editor0Commit (API 1)"
Write-Host "  UI0: $ui0Commit (API 91)"
Write-Host "  ground0: $ground0Commit (Text 1, Presentation 1)"
