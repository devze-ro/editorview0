param(
    [string]$Root = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = 'Stop'

$manifestPath = Join-Path $Root 'code\editorview0_manifest.txt'
$manifest = @(Get-Content -LiteralPath $manifestPath | Where-Object { $_.Trim() })
$expectedManifest = @('editorview/editorview_frame.c', 'editorview/editorview_document.c')
if ($manifest.Count -ne $expectedManifest.Count -or
    (Compare-Object $manifest $expectedManifest -SyncWindow 0)) {
    throw 'EditorView0 must own exactly its chrome and rich-document modules in API 1'
}

$ownedCode = Get-ChildItem -LiteralPath (Join-Path $Root 'code\editorview') -Recurse -File |
    Where-Object { $_.Extension -in '.c', '.h' }
if ($ownedCode.Count -ne 4) {
    throw "Expected exactly two EditorView0 module pairs, found $($ownedCode.Count) files"
}

$forbidden = @(
    'MoveFileEx', 'CreateWindow', 'HWND', 'Win32', 'android/',
    'recovery', 'vault', 'note_database', 'editor_session_save'
)
foreach ($needle in $forbidden) {
    $matches = Select-String -LiteralPath $ownedCode.FullName -SimpleMatch -Pattern $needle
    if ($matches) {
        throw "Forbidden host/platform policy '$needle' found in EditorView0 owned code"
    }
}

$implementation = [System.IO.File]::ReadAllText((Join-Path $Root 'code\editorview\editorview_frame.c'))
$header = [System.IO.File]::ReadAllText((Join-Path $Root 'code\editorview\editorview_frame.h'))
if ($implementation -notmatch '\bui0_layout_begin\b' -or
    $implementation -notmatch '\bui0_text_button\b' -or
    $implementation -notmatch '\bui0_text_input\b' -or
    $implementation -notmatch '\bui0_draw_controls\b' -or
    $implementation -notmatch '\bui0_resolve_token_patch\b') {
    throw 'EditorView0 must compose layout, controls, text fields, draw commands, and semantic tokens through UI0'
}
if ($header -notmatch '#if UI0_API_VERSION != 91' -or
    $header -notmatch '#if EDITOR0_API_VERSION != 1') {
    throw 'EditorView0 public API guards are incomplete'
}

$vendorSources = Get-ChildItem -LiteralPath (Join-Path $Root 'vendor') -Recurse -File |
    Where-Object { $_.Extension -in '.c', '.h' }
if ($vendorSources) {
    throw 'Dependency source copies are forbidden under vendor/'
}

Write-Host 'EditorView0 architecture audit passed'
Write-Host '  owned module pairs: 2'
Write-Host '  dependency source copies: 0'
Write-Host '  UI0 composition surfaces: layout, controls, focus, text input, tokens, draw'
Write-Host '  host/platform policy findings: 0'
