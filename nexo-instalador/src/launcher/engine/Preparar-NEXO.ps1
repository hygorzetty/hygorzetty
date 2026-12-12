#Requires -Version 5.1
# SPDX-License-Identifier: GPL-3.0-or-later
# NEXO 1.1, menu externo e dois controladores de distância. Compilação local sobre uma cópia da PLAY 020.1.
[CmdletBinding()]
param([switch]$Interativo, [string]$BasePath = '')
Set-StrictMode -Version 3.0
$ErrorActionPreference = 'Stop'
$utf = [Text.UTF8Encoding]::new($false, $true)
$commit = '68ab8ca4225e43c7211ad1c96bd2a43694b760ef'
$marker = 'NEXO_MENU_V2_2026'
$toolchain = 'stable-x86_64-pc-windows-msvc'
$previous = @{}
$work = $null

function Assert-NexoPath([string]$Path) {
    if (([IO.File]::GetAttributes($Path) -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
        throw "O caminho é um link ou uma junção. Use arquivos locais. $Path"
    }
}

function New-NexoDirectory([string]$Path) {
    if (Test-Path -LiteralPath $Path) { throw "A pasta de destino já existe. $Path" }
    [void][IO.Directory]::CreateDirectory($Path)
    Assert-NexoPath $Path
}

function Get-NexoHash([string]$Path) {
    Assert-NexoPath $Path
    return (Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToLowerInvariant()
}

function Read-NexoSource([string]$Path, [string]$Expected) {
    Assert-NexoPath $Path
    $code = [IO.File]::ReadAllText($Path, $utf).Replace("`r`n", "`n")
    $hash = [Security.Cryptography.SHA256]::Create()
    try {
        $actual = [BitConverter]::ToString($hash.ComputeHash($utf.GetBytes($code))).Replace('-', '')
        if ($actual -ine $Expected) { throw "O fonte difere da edição 020.1 esperada. $Path" }
    } finally { $hash.Dispose() }
    return $code
}

function Copy-NexoSource([string]$From, [string]$To, [int]$Depth = 0) {
    if ($Depth -gt 64) { throw 'Estrutura de pastas fora do padrão.' }
    Assert-NexoPath $From
    New-NexoDirectory $To
    foreach ($item in [IO.Directory]::EnumerateFileSystemEntries($From)) {
        $name = [IO.Path]::GetFileName($item)
        if ($Depth -eq 0 -and $name -in @('.git', 'target')) { continue }
        Assert-NexoPath $item
        $copy = Join-Path $To $name
        if ([IO.Directory]::Exists($item)) { Copy-NexoSource $item $copy ($Depth + 1) }
        else { [IO.File]::Copy($item, $copy, $false) }
    }
}

function Copy-NexoRuntime([string]$From, [string]$To) {
    # Lista positiva. Não trazer executáveis antigos, injetores, scripts, ASIs ou pacotes de mods.
    $sets = [ordered]@{
        'D3D12' = '^D3D12(Core|SDKLayers)\.dll$'
        'dlss' = '^nvngx_dlss(g|d|i)?\.dll$'
        'fsr' = '^amd_fidelityfx(_[a-z0-9]+)+_dx12\.dll$'
        'shader-replace' = '^[a-z0-9_.-]+\.(dxil|interface|views|json|dxbc|bin|txt)$'
    }
    New-NexoDirectory $To
    foreach ($leaf in 'SDL3.dll','DStorage.dll','DStorageCore.dll','dxcompiler.dll','dxil.dll','dittosr.dll') {
        $path = Join-Path $From $leaf
        if ([IO.File]::Exists($path)) {
            Assert-NexoPath $path
            [IO.File]::Copy($path, (Join-Path $To $leaf), $false)
        }
    }
    if ([IO.Directory]::Exists((Join-Path $From 'streamline'))) {
        $sets['streamline'] = '^(sl\.(interposer|common|dlss_g|dlss|reflex|pcl)|nvngx_dlssg?)\.dll$'
    }
    foreach ($folder in $sets.Keys) {
        $origin = Join-Path $From $folder
        $dest = Join-Path $To $folder
        Assert-NexoPath $origin
        New-NexoDirectory $dest
        foreach ($item in [IO.Directory]::EnumerateFiles($origin)) {
            $name = [IO.Path]::GetFileName($item)
            if ($name -notmatch $sets[$folder]) { continue }
            Assert-NexoPath $item
            [IO.File]::Copy($item, (Join-Path $dest $name), $false)
        }
    }
    foreach ($part in 'D3D12\D3D12Core.dll', 'dlss\nvngx_dlss.dll', 'fsr\amd_fidelityfx_loader_dx12.dll') {
        if (![IO.File]::Exists((Join-Path $To $part))) { throw "Componente ausente em Larp\bin. $part" }
    }
    if (![IO.Directory]::GetFiles((Join-Path $To 'shader-replace'), '*.dxil').Length) {
        throw 'Não há shaders de substituição compilados.'
    }
}

function Set-NexoBuildVar([string]$Key, $Value) {
    $previous[$Key] = [Environment]::GetEnvironmentVariable($Key, 'Process')
    [Environment]::SetEnvironmentVariable($Key, $Value, 'Process')
}

# As correspondências abaixo são literais e únicas. Os hashes são dos arquivos
# originais, com finais de linha LF. Nunca executar o patch na instalação de uso.
function Set-NexoPiece([string]$Text,[string]$Before,[string]$After) {
    $before = $Before.Replace(([string][char]13 + [char]10),[string][char]10)
    $after = $After.Replace(([string][char]13 + [char]10),[string][char]10)
    $pos = $Text.IndexOf($before,[StringComparison]::Ordinal)
    if ($pos -lt 0 -or $Text.LastIndexOf($before,[StringComparison]::Ordinal) -ne $pos) {
        throw "A revisão não contém a âncora esperada uma única vez. $before"
    }
    return $Text.Remove($pos,$before.Length).Insert($pos,$after)
}

function Set-NexoBlock([string]$Text,[string]$Begin,[string]$End,[string]$Replacement) {
    $Begin = $Begin.Replace(([string][char]13 + [char]10),[string][char]10)
    $End = $End.Replace(([string][char]13 + [char]10),[string][char]10)
    $first = $Text.IndexOf($Begin,[StringComparison]::Ordinal)
    if ($first -lt 0 -or $Text.LastIndexOf($Begin,[StringComparison]::Ordinal) -ne $first) {
        throw "Início de trecho inesperado. $Begin"
    }
    $next = $Text.IndexOf($End,$first + $Begin.Length,[StringComparison]::Ordinal)
    if ($next -lt 0) { throw "Fim de trecho inesperado. $End" }
    $body = $Replacement.Replace(([string][char]13 + [char]10),[string][char]10)
    if ($body -and !$body.EndsWith([string][char]10)) { $body += [char]10 }
    return $Text.Remove($first,$next-$first).Insert($first,$body)
}

function Update-NexoController([string]$SourceDir, [string]$InputDir) {
    # Mesma ponte de quadros, dois controladores independentes. A opção do
    # iniciador é lida uma vez por processo e a política não muda no meio de uma janela.
    $gpu = Join-Path $SourceDir 'crates\larp-gpu'
    $c = Join-Path $gpu 'src\play020.c'
    $rs = Join-Path $gpu 'src\play020.rs'
    $build = Join-Path $gpu 'build.rs'
    [void](Read-NexoSource $c '47fab59fb0a894ba70768468acdb2a88ae631dd9bb7c1c32aeabef26d26e0445')
    $rust = Read-NexoSource $rs '0c039e971fde2c3d8192ad99f9dd5697c1f99dfe03ee74adf15ef40293a16b79'
    $builder = Read-NexoSource $build 'c7233353bc72fb264474026dfe1eb8751e1037c0c06bdf2650bd2bccf4d6bd12'
    $ctrl = Read-NexoSource (Join-Path $InputDir 'controle.c') 'a116795f7e0460e131c81720a9e98754f7cae137b74e5513df46a0c857de8741'
    $test = Read-NexoSource (Join-Path $InputDir 'ffi_test.rs.txt') '41e55194742472dd22e9d5289a4e7f5e7bca218a0dab2415f8f392ddff909201'
    $ctrl = Set-NexoPiece $ctrl 'uint32_t victory020_step(' 'uint32_t nexo_step('
    $nexo = Join-Path $gpu 'src\nexo_lod.c'
    if (Test-Path -LiteralPath $nexo) { throw "O módulo de distância já existe. $nexo" }
    [IO.File]::WriteAllText($nexo,$ctrl,$utf)
    $builder = Set-NexoPiece $builder '    cc::Build::new().file("src/play020.c").compile("victory020");' @'
    println!("cargo:rerun-if-changed=src/nexo_lod.c");
    cc::Build::new().file("src/play020.c").file("src/nexo_lod.c").compile("victory020");
'@
    [IO.File]::WriteAllText($build,$builder,$utf)
    $rust = Set-NexoPiece $rust 'unsafe extern "C" {' @'
unsafe extern "C" {
    fn nexo_step(s: *mut u32, dt_us: u32, draws: u32, vram_pm: u32, flags: u32) -> u32;
'@
    $rust = Set-NexoBlock $rust 'fn step(words:' 'pub(crate) fn frame(' @'
fn step_for(nexo: bool, words: &mut [u32; 16], dt: u32, draws: u32, pm: u32, flags: u32) -> u32 {
    let run = if nexo { nexo_step } else { victory020_step };
    // SAFETY: both C routines have the same ABI and borrow only these 16 words.
    unsafe { run(words.as_mut_ptr(), dt, draws, pm, flags) }.clamp(60, 100)
}

fn step(words: &mut [u32; 16], dt: u32, draws: u32, pm: u32, flags: u32) -> u32 {
    static NEXO: std::sync::OnceLock<bool> = std::sync::OnceLock::new();
    let selected = *NEXO.get_or_init(|| std::env::var("NEXO_LOD").as_deref() == Ok("1"));
    step_for(selected, words, dt, draws, pm, flags)
}

'@
    $testStart = '    fn play020_ffi_and_bounds() {'
    $testEnd = '    fn play020_no_stale_publish_after_override() {'
    $start = $rust.IndexOf($testStart,[StringComparison]::Ordinal)
    $after = $rust.IndexOf($testEnd,[StringComparison]::Ordinal)
    if ($start -lt 0 -or $after -le $start) { throw 'Testes da ponte Rust ausentes.' }
    $old = $rust.Substring($start,$after-$start)
    $new = $test.TrimEnd().Replace('fn play020_ffi_and_bounds()', 'fn play020_nexo_ffi_and_bounds()').Replace('step(&mut','step_for(true, &mut')
    $suite = $old.Replace('step(&mut','step_for(false, &mut') + $new.Substring($new.IndexOf('fn play020_nexo')) + [Environment]::NewLine + '    #[test]' + [Environment]::NewLine
    $rust = Set-NexoPiece $rust $old $suite
    [IO.File]::WriteAllText($rs,$rust,$utf)
}

function Update-NexoInput([string]$SourceDir,[string]$InputDir) {
    $hle = Join-Path $SourceDir 'crates\larp-hle\src'
    $inputPath = Join-Path $hle 'modules\gameinput.rs'
    $mousePath = Join-Path $hle 'modules\gameinput\mouse.rs'
    $settingsPath = Join-Path $hle 'settings.rs'
    $menuPath = Join-Path $hle 'settings\menu.rs'
    $keys = Read-NexoSource $inputPath '9b2006c5db0c77b558844ef2cb539512c40d3ce4d6b632440340bb833b002d49'
    $mouse = Read-NexoSource $mousePath '0080c1adf41d35829f8ba3bdc12c09a1c03bda06006b33f731197239b042121d'
    $settings = Read-NexoSource $settingsPath '531a77b87b1bde06b7c6baf7e149241b3a9b9b91c2c063db193a0d38996fec59'
    $menu = Read-NexoSource $menuPath '5bacbb018dc7ebfc4ec5dae9afe20e56bc79ed9b4ad87896199f686054bb74f6'
    $panel = Join-Path $InputDir 'painel.rs'
    Assert-NexoPath $panel
    [IO.File]::Copy($panel,(Join-Path $hle 'settings\painel.rs'),$false)
    $settings = Set-NexoPiece $settings 'mod play020;' @'
mod play020;
mod painel;
'@
    $menu = Set-NexoPiece $menu '    s.menu.last_pad_buttons = pad_buttons;' @'
    super::painel::poll(s);
    s.menu.last_pad_buttons = pad_buttons;
'@
    [IO.File]::WriteAllText($settingsPath,$settings,$utf)
    [IO.File]::WriteAllText($menuPath,$menu,$utf)
    # Filtrar F10 junto com o F9 já reservado pelo medidor. O controle ainda
    # entrega seus botões ao jogo. Nenhuma tecla global do Windows é alterada.
    $keys = Set-NexoPiece $keys '    keys.retain(|k| k.virtual_key != F9);' '    keys.retain(|k| k.virtual_key != F9 && k.virtual_key != 0x79);'
    $keys = Set-NexoPiece $keys 'Virtual keys: F10, F7,' 'Virtual keys: F7,'
    $keys = Set-NexoBlock $keys '    const KEYS: [(u8, u32); 15] = [' '        (0x76, menu::FIRST_PERSON),' @'
    const KEYS: [(u8, u32); 14] = [
'@
    $keys = Set-NexoBlock $keys '        // Controller toggle for the F10 settings menu' '        held |= BUTTONS.iter()' ''
    $keys = Set-NexoPiece $keys '    assert_eq!((ch, cb), (menu::TOGGLE, VIEW | MENU));' '    assert_eq!((ch, cb), (0, VIEW | MENU));'
    $keys = Set-NexoPiece $keys '    menu::input_with_state(held, pad_buttons, &raw_vks)' '    menu::input_with_state(held & !menu::TOGGLE, pad_buttons, &raw_vks)'
    $keys += @'

#[cfg(test)]
#[test]
fn nexo_menu_shortcuts_disabled() {
    use crate::settings as menu;
    let key = |virtual_key| KeyState { virtual_key, ..Default::default() };
    let (a, _, _) = menu_poll_state(&[None; PADS], &[key(0x79)]);
    assert_eq!(a, 0);
    let (a, _, _) = menu_poll_state(&[None; PADS], &[key(0x79),key(0x76)]);
    assert_eq!(a, menu::FIRST_PERSON);
    for buttons in [VIEW | MENU, LEFT_SHOULDER | RIGHT_SHOULDER | VIEW] {
        let pad = PadState { buttons, ..Default::default() };
        let (held, raw, _) = menu_poll_state(&[Some(pad), None, None, None], &[]);
        assert_eq!(held & menu::TOGGLE, 0);
        assert_eq!(raw, buttons);
    }
}
'@
    [IO.File]::WriteAllText($inputPath,$keys,$utf)
    # Consumir somente os eventos F10 do próprio jogo, antes da captura e da
    # lógica do mapa. A tecla não toca no cursor, mesmo com Alt ou repetição.
    $mouse = Set-NexoPiece $mouse '    reconcile_thread_cursor();

    let target = hwnd as usize;' @'
    if wparam == 0x79 && matches!(message, wm::WM_KEYDOWN | wm::WM_SYSKEYDOWN | wm::WM_KEYUP | wm::WM_SYSKEYUP) {
        return true;
    }
    reconcile_thread_cursor();

    let target = hwnd as usize;
'@
    $mouse = Set-NexoBlock $mouse '        wm::WM_SYSKEYDOWN => {
            // On Windows, F10' '                && !menu_open
                && !REBIND_CAPTURING' @'
        wm::WM_SYSKEYDOWN => false,
        wm::WM_KEYDOWN => {
            let is_repeat = (lparam & (1 << 30)) != 0;
            if !is_repeat
'@
    $mouse = Set-NexoPiece $mouse 'fn syskeydown_f10_releases_mouse_capture_without_releasing_on_other_syskeys()' 'fn nexo_f10_preserves_mouse_capture()'
    $mouse = Set-NexoBlock $mouse '        // Windows delivers F10 via WM_SYSKEYDOWN:' '        // Once the menu opens,' @'
        for msg in [wm::WM_SYSKEYDOWN, wm::WM_KEYDOWN, wm::WM_SYSKEYUP, wm::WM_KEYUP] {
            assert!(handle_window_message(hwnd, msg, 0x79, 0));
            assert!(mouse_captured());
            assert_eq!(MENU_CAPTURE.load(Ordering::Relaxed), MENU_CAP_IDLE);
        }

'@
    $mouse = Set-NexoPiece $mouse '        assert!(!handle_window_message(hwnd, wm::WM_KEYDOWN, 0x79, 0));' '        assert!(handle_window_message(hwnd, wm::WM_KEYDOWN, 0x79, 0));'
    $mouse = Set-NexoPiece $mouse '        assert!(!handle_window_message(hwnd, wm::WM_SYSKEYDOWN, 0x79, 0));' '        assert!(handle_window_message(hwnd, wm::WM_SYSKEYDOWN, 0x79, 0));'
    $mouse = Set-NexoBlock $mouse '        // (d) VK_F10 (WM_SYSKEYDOWN)' '        // Background TITLE_HWND focus loss while F10 menu is open' @'
        // (d) F10 has no effect on the presenter, even when its mouse is captured.
        assert!(larp_gpu::dispatch_presenter_message(presenter_hwnd, wm::WM_SYSKEYDOWN, 0x79, 0));
        assert!(mouse_captured());
        assert_eq!(CAPTURE_HWND.load(Ordering::Acquire), PRESENTER_RAW);
        assert_eq!(raw_input_hwnd(), PRESENTER_RAW);
        assert_eq!(MENU_CAPTURE.load(Ordering::Relaxed), MENU_CAP_IDLE);
        assert!(MockOsGuard::take_ops().is_empty());

        // Simulate an unrelated focus change to retain the cursor handoff tests.
        crate::settings::set_menu_open_for_test(true);
        assert!(!larp_gpu::dispatch_presenter_message(presenter_hwnd, wm::WM_MOUSEMOVE, 0, 0));
        assert!(!mouse_captured());
        assert_eq!(MENU_CAPTURE.load(Ordering::Relaxed), MENU_CAP_OPEN);
        assert_eq!(MockOsGuard::take_ops(), vec![MockOsOp::Unclip, MockOsOp::ShowCursor]);

'@
    [IO.File]::WriteAllText($mousePath,$mouse,$utf)
}

function Update-NexoProfile([string]$SourceDir) {
    $path = Join-Path $SourceDir 'apps\larp\src\run.rs'
    $game = Read-NexoSource $path 'd856b0961dfad86ff5e6be93f7d83233d5878f7492e47ec91f80f7803897f553'
    $game = Set-NexoPiece $game 'pub fn run(' @'
// NEXO v2: only the settings move. Title storage keeps its own data directory.
fn nexo_profile() -> Result<std::path::PathBuf> {
    let dir = std::path::PathBuf::from(std::env::var_os("NEXO_PROFILE").context("Perfil NEXO ausente")?);
    anyhow::ensure!(dir.is_absolute() && dir.is_dir(), "Pasta de perfil NEXO inválida");
    for name in ["settings.ini", "menu_style.ini", "controls.ini"] {
        let file = dir.join(name);
        anyhow::ensure!(file.is_file(), "Perfil NEXO incompleto. Falta {name}");
        let _check = std::fs::File::open(&file).with_context(|| format!("Arquivo de perfil indisponível. {name}"))?;
    }
    let controls = std::path::PathBuf::from(std::env::var_os("LARP_CONTROLS_INI").context("Caminho dos controles ausente")?);
    anyhow::ensure!(controls == dir.join("controls.ini"), "Caminho dos controles diferente do perfil");
    Ok(dir.join("settings.ini"))
}

pub fn run(
'@
    $game = Set-NexoPiece $game '    let settings = cfg.data_dir.join(format!("{:08X}", title.id)).join("settings.ini");' '    let settings = nexo_profile()?;'
    $game = Set-NexoPiece $game '    let chosen = larp_hle::settings::chosen_console(&larp_hle::runtime::title().settings_file());' '    let chosen = larp_hle::settings::chosen_console(&settings);'
    $game = Set-NexoBlock $game '    larp_hle::settings::load(larp_hle::runtime::title().settings_file());' '    if let Some(res) = larp_hle::settings::requested_resolution()' @'
    larp_hle::settings::load(settings);
    tracing::info!("NEXO_MENU_V2_2026 menu=externo f10=off");

'@
    $game = Set-NexoPiece $game '    let settings = storage.with_file_name("settings.ini");' @'
    let settings = if std::env::var_os("NEXO_PROFILE").is_some() {
        let Ok(profile) = nexo_profile() else { return (stream, card) };
        profile
    } else {
        storage.with_file_name("settings.ini")
    };
'@
    [IO.File]::WriteAllText($path,$game,$utf)
}


try {
    if ($env:OS -ne 'Windows_NT' -or ![Environment]::Is64BitProcess) {
        throw 'Use o PowerShell de 64 bits no Windows.'
    }
    $local = [Environment]::GetFolderPath('LocalApplicationData')
    if (!$local) { throw 'Pasta local do usuário indisponível.' }
    if ($BasePath) {
        if ($BasePath -notmatch '^[A-Za-z]:\\') { throw 'Informe a pasta absoluta da PLAY 020.1 em uma unidade local.' }
        $base = [IO.Path]::GetFullPath($BasePath)
    } else {
        $base = Join-Path $local 'VICTORY-PLAY-020'
    }
    $root = Join-Path $local 'NEXO'
    $publish = Join-Path $root 'motor-v2'
    $bin = Join-Path $base 'Larp\bin'
    $manifest = Join-Path $base 'manifest.json'
    Assert-NexoPath $local
    if (![IO.Directory]::Exists($root)) { New-NexoDirectory $root }
    Assert-NexoPath $root
    if (Test-Path -LiteralPath $publish) { throw "Já existe um motor em $publish. A cópia foi preservada." }
    Write-Host '[1/4] Verificando a instalação local da PLAY 020 e as ferramentas de compilação.'
    foreach ($path in $base, (Join-Path $base 'Larp'), $bin, $manifest, (Join-Path $base 'src')) {
        Assert-NexoPath $path
    }
    $original = [IO.File]::ReadAllText($manifest, $utf) | ConvertFrom-Json
    if ($original.commit -cne $commit -or $original.marker -cne 'VICTORY_PLAY020_RC4_V1' -or
        $original.sha256 -ine (Get-NexoHash (Join-Path $bin 'larp.exe'))) {
        throw 'O manifesto e o executável da PLAY 020 não correspondem à base esperada.'
    }
    # Chamar os programas já instalados. Não pedir ao rustup que instale uma versão.
    $rustHome = if ($env:RUSTUP_HOME) { $env:RUSTUP_HOME } else { Join-Path $env:USERPROFILE '.rustup' }
    $tools = Join-Path $rustHome "toolchains\$toolchain\bin"
    if (![IO.File]::Exists((Join-Path $tools 'cargo.exe'))) {
        $rust = Get-Command -Name 'rustc.exe' -CommandType Application -ErrorAction SilentlyContinue |
            Select-Object -First 1
        if (!$rust -or [IO.File]::Exists((Join-Path ([IO.Path]::GetDirectoryName($rust.Source)) 'rustup.exe'))) {
            throw "Falta o Rust estável MSVC x64 instalado em $tools."
        }
        $tools = [IO.Path]::GetDirectoryName($rust.Source)
    }
    $cargo = Join-Path $tools 'cargo.exe'
    $rustc = Join-Path $tools 'rustc.exe'
    if (![IO.File]::Exists($rustc) -or ![IO.File]::Exists($cargo)) { throw 'Falta Rust ou Cargo x64.' }
    Set-NexoBuildVar 'PATH' ($tools + ';' + $env:PATH)
    Set-NexoBuildVar 'RUSTUP_TOOLCHAIN' $toolchain
    Set-NexoBuildVar 'RUSTUP_AUTO_INSTALL' '0'
    Set-NexoBuildVar 'CARGO_NET_OFFLINE' 'true'
    Set-NexoBuildVar 'CARGO_TERM_COLOR' 'never'
    Set-NexoBuildVar 'RUSTC' $rustc
    Set-NexoBuildVar 'LARP_COMMIT' ($commit.Substring(0, 12) + '-nexo')
    foreach ($key in 'CARGO_BUILD_TARGET','CARGO_BUILD_BUILD_DIR','LARP_BUILD','RUSTC_WRAPPER','RUSTC_WORKSPACE_WRAPPER') {
        Set-NexoBuildVar $key $null
    }
    $info = & $rustc -vV
    if ($LASTEXITCODE -ne 0 -or $info -notcontains 'host: x86_64-pc-windows-msvc') {
        throw 'O compilador Rust precisa ser da plataforma x86_64-pc-windows-msvc.'
    }
    if ($info[0] -match '^rustc (\d+\.\d+\.\d+)' -and ([version]$Matches[1] -lt [version]'1.88.0')) {
        throw 'Esta edição exige Rust estável 1.88 ou mais recente.'
    }
    $work = Join-Path $root ('build-' + [Guid]::NewGuid().ToString('N').Substring(0, 12))
    New-NexoDirectory $work
    $stage = Join-Path $work 'v2'
    $target = Join-Path $work 'target'
    New-NexoDirectory $stage
    $src = Join-Path $stage 'src'
    $runtime = Join-Path $stage 'Larp\bin'
    New-NexoDirectory (Join-Path $stage 'Larp')
    Set-NexoBuildVar 'CARGO_TARGET_DIR' $target
    Write-Host '[2/4] Preparando a cópia privada e conferindo os fontes da interface.'
    Copy-NexoSource (Join-Path $base 'src') $src
    Update-NexoController $src $PSScriptRoot
    Update-NexoInput $src $PSScriptRoot
    Update-NexoProfile $src
    Copy-NexoRuntime $bin $runtime
    Push-Location -LiteralPath $src
    try {
        Write-Host '[3/4] Testando a integração em modo offline. O primeiro teste pode demorar.'
        foreach ($suite in 'larp-gpu', 'larp-hle') {
            $filter = if ($suite -eq 'larp-gpu') { 'play020' } else { 'nexo_' }
            $lines = & $cargo test -p $suite --lib $filter --locked --offline -- --test-threads=1 |
                ForEach-Object { Write-Host $_; $_ }
            $report = $lines -join [char]10
            if ($LASTEXITCODE -ne 0 -or !($report -match 'test result: ok\.\s+[1-9]\d* passed;')) {
                throw "Os testes de $suite falharam. Confira o cache local do Cargo, o MSVC e o Windows SDK."
            }
            $must = if ($suite -eq 'larp-gpu') {
                'play020_ffi_and_bounds', 'play020_nexo_ffi_and_bounds','play020_no_stale_publish_after_override'
            } else {
                'nexo_menu_shortcuts_disabled', 'nexo_f10_preserves_mouse_capture'
            }
            foreach ($test in $must) {
                if ($report -notmatch "(?:^|::)$test \.\.\. ok\b") { throw "Teste obrigatório ausente. $test" }
            }
        }
        Write-Host '[4/4] Compilando a versão de uso e verificando o novo motor.'
        & $cargo build --release -p larp --locked --offline
        if ($LASTEXITCODE -ne 0) { throw 'A compilação falhou. Confira as mensagens acima e o DXC do Windows SDK.' }
    } finally { Pop-Location }
    $built = Join-Path $target 'release\larp.exe'
    $out = Join-Path $runtime 'larp.exe'
    $digest = Get-NexoHash $built
    $identifiers = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($built))
    if ($digest -ieq $original.sha256 -or !$identifiers.Contains($marker) -or !$identifiers.Contains('NEXO_LOD_V1_2026')) {
        throw 'Os identificadores do menu e do controle NEXO não foram encontrados no novo executável.'
    }
    [IO.File]::Copy($built, $out, $false)
    if ((Get-NexoHash $out) -cne $digest) { throw 'A cópia do novo executável não confere.' }
    $meta = [ordered]@{ commit = $commit; marker = $marker; sha256 = $digest; built_utc = [DateTime]::UtcNow.ToString('o') }
    [IO.File]::WriteAllText((Join-Path $stage 'manifest.json'), ($meta | ConvertTo-Json), $utf)
    [IO.Directory]::Move($stage, $publish)
    Write-Host "Motor publicado em $publish" -ForegroundColor Green
    Write-Host 'Menu pronto. As partidas iniciadas pelo NEXO usarão as opções do painel externo.'
    # Limpar somente os produtos temporários deste Cargo após publicar e validar a cópia.
    try {
        Assert-NexoPath $work
        Assert-NexoPath $target
        if ([IO.Path]::GetDirectoryName($target) -ceq $work -and [IO.Path]::GetFileName($target) -ceq 'target') {
            [IO.Directory]::Delete($target, $true)
            if (![IO.Directory]::GetFileSystemEntries($work).Length) { [IO.Directory]::Delete($work, $false) }
        }
    } catch {
        Write-Warning 'A limpeza do diretório temporário ficou incompleta. A cópia publicada continua disponível.'
    }
} catch {
    Write-Host ('Preparação interrompida. ' + $_.Exception.Message) -ForegroundColor Red
    if ($Interativo) { [void](Read-Host 'Pressione Enter para voltar ao menu') }
    exit 1
} finally {
    foreach ($key in $previous.Keys) {
        [Environment]::SetEnvironmentVariable($key, $previous[$key], 'Process')
    }
    if ($work -and [IO.Directory]::Exists($work)) {
        Write-Host "Pasta temporária desta compilação, que pode ser removida após o término do script: $work"
    }
}
