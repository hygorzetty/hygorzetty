// SPDX-License-Identifier: GPL-3.0-or-later
//! Recebe mudanças do NEXO no mesmo ponto em que o motor recebe ações de menu.
use super::{State, extra, share};
use std::{path::PathBuf, time::{Duration, Instant}, sync::OnceLock, fs};

struct Canal {
    pedido: PathBuf,
    resposta: PathBuf,
}
static CANAL: OnceLock<Option<Canal>> = OnceLock::new();
thread_local! { static ULTIMA: std::cell::Cell<Option<Instant>> = const { std::cell::Cell::new(None) }; }
fn canal() -> Option<Canal> {
    let dir = PathBuf::from(std::env::var_os("NEXO_PROFILE")?);
    if !dir.is_absolute() { return None; }
    let pid = std::process::id();
    Some(Canal { pedido:dir.join(format!("aplicar-{pid}.ini")), resposta:dir.join(format!("retorno-{pid}.txt")) })
}

fn aplicar(s: &mut State, text: &str) -> Result<String,String> {
    let mut lines = share::parse(text)?;
    let mut panel = None;
    let mut toggle = false;
    let mut pending = false;
    lines.retain(|line| {
        if line.section != "nexo" { return true; }
        match (line.key.as_str(),line.value.as_str()) {
            ("panel", "mini") => panel = Some(1),
            ("panel", "0") => panel = Some(0),
            ("panel", "1") => panel = Some(2),
            ("toggle","1") => toggle=true,
            ("next","1") => pending=true,
            _ => {}
        }
        false
    });
    let plan = share::plan(&lines);
    let r = share::apply(s,plan);
    let mut accepted = r.applied;
    if let (Some(i),Some(v)) = (extra::start("panel_shown"),panel) {
        extra::set(s,i,v);
        accepted += 1;
    }
    if toggle {
        if super::play020::available() {
            let on = super::play020::toggle();
            accepted += 1;
            println!("NEXO distância automática = {on}");
        } else { pending=true; }
    }
    Ok(format!("ok {} {} {}",accepted,r.skipped.len()+r.ignored,u8::from(r.restart || pending)))
}

pub(super) fn poll(s: &mut State) {
    let Some(ch) = CANAL.get_or_init(canal) else {return};
    let now=Instant::now();
    if ULTIMA.with(|t| match t.get() {
        Some(last) if now.duration_since(last)<Duration::from_millis(500) => true,
        _ => { t.set(Some(now)); false }
    }) {return;}
    let Ok(m) = fs::symlink_metadata(&ch.pedido) else {return};
    if !m.is_file() || m.len()>131072 {return;}
    // Renomear antes da aplicação impede que a mesma solicitação seja consumida duas vezes.
    let reading=ch.pedido.with_extension("lendo");
    if fs::rename(&ch.pedido,&reading).is_err() {return;}
    let answer=fs::read_to_string(&reading).map_err(|e|e.to_string())
        .and_then(|t| aplicar(s,&t)).unwrap_or_else(|_|"erro".to_owned());
    let _=fs::remove_file(&reading);
    let temp=ch.resposta.with_extension("tmp");
    if fs::write(&temp,answer).is_ok() {let _=fs::rename(temp,&ch.resposta);}
}
