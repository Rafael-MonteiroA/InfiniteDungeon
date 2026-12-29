#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
use serde_json::{json, Value};
use tauri::Manager;
use std::{
    io::{ErrorKind, Read, Write},
    sync::{
        atomic::{AtomicU32, Ordering},
        Arc, Mutex,
    },
    time::{Duration, Instant},
};
mod mining;
mod mining_profile;
type SerialLink = Arc<Mutex<Option<(String, Box<dyn serialport::SerialPort>)>>>;
struct Link(SerialLink);
static REQUEST_ID: AtomicU32 = AtomicU32::new(1);
#[tauri::command]
fn ports() -> Result<Vec<String>, String> {
    serialport::available_ports()
        .map(|p| p.into_iter().map(|x| x.port_name).collect())
        .map_err(|e| e.to_string())
}
#[tauri::command]
async fn disconnect(
    link: tauri::State<'_, Link>,
    miner: tauri::State<'_, mining::MiningManager>,
) -> Result<(), String> {
    let link = link.0.clone();
    let miner = miner.inner().clone();
    tauri::async_runtime::spawn_blocking(move || {
        mining::stop_session(&miner)?;
        *link.lock().map_err(|e| e.to_string())? = None;
        Ok(())
    })
    .await
    .map_err(|e| e.to_string())?
}
#[tauri::command]
async fn request(
    link: tauri::State<'_, Link>,
    port: String,
    command: String,
    payload: Value,
) -> Result<Value, String> {
    let link = link.0.clone();
    tauri::async_runtime::spawn_blocking(move || request_serial(link, port, command, payload))
        .await
        .map_err(|e| e.to_string())?
}
fn transient_read_error(e: &std::io::Error) -> bool {
    e.kind() == ErrorKind::TimedOut
        || e.kind() == ErrorKind::Interrupted
        || e.raw_os_error() == Some(121)
}
fn request_serial(
    link: SerialLink,
    port: String,
    command: String,
    payload: Value,
) -> Result<Value, String> {
    let mut guard = link.lock().map_err(|e| e.to_string())?;
    if guard.as_ref().map(|x| x.0.as_str()) != Some(port.as_str()) {
        *guard = None;
        let p = serialport::new(&port, 115200)
            .timeout(Duration::from_millis(250))
            .open()
            .map_err(|e| format!("Não foi possível abrir {}: {}", port, e))?;
        *guard = Some((port, p));
    }
    let result = (|| {
        let p = &mut guard.as_mut().unwrap().1;
        let id = REQUEST_ID
            .fetch_update(Ordering::Relaxed, Ordering::Relaxed, |n| {
                Some(if n >= i32::MAX as u32 { 1 } else { n + 1 })
            })
            .unwrap();
        let msg = json!({"type":command,"requestId":id,"payload":payload}).to_string() + "\n";
        let write_error = |_: std::io::Error| {
            "Falha no envio USB. Verifique a conexão antes de repetir a ação.".to_string()
        };
        if msg.len() > 96 {
            p.write_all(b"\n").map_err(write_error)?;
            for chunk in msg.as_bytes().chunks(16) {
                p.write_all(chunk).map_err(write_error)?;
                std::thread::sleep(Duration::from_millis(25));
            }
        } else {
            p.write_all(msg.as_bytes()).map_err(write_error)?;
        }
        let end = Instant::now() + Duration::from_secs(8);
        let mut line = Vec::new();
        let mut buf = [0u8; 256];
        while Instant::now() < end {
            let size = p.bytes_to_read().unwrap_or(0).clamp(1, buf.len() as u32) as usize;
            match p.read(&mut buf[..size]) {
                Ok(n) => {
                    for &b in &buf[..n] {
                        if b == b'\n' {
                            if let Ok(v) = serde_json::from_slice::<Value>(&line) {
                                if v["type"] == "RESPONSE" && v["requestId"] == id {
                                    return Ok(v);
                                }
                            }
                            line.clear();
                        } else if line.len() < 16384 {
                            line.push(b);
                        } else {
                            line.clear();
                        }
                    }
                }
                Err(e) if transient_read_error(&e) => (),
                Err(e) => return Err(format!("Conexão USB interrompida: {}", e)),
            }
        }
        Err("A LilyGO não respondeu no prazo. Verifique o resultado de uma ação antes de repeti-la.".into())
    })();
    if result.is_err() {
        *guard = None;
    }
    result
}
fn main() {
    tauri::Builder::default()
        .setup(|app| {
            let icon = tauri::image::Image::from_bytes(include_bytes!("../icons/icon.png"))?;
            if let Some(window) = app.get_webview_window("main") {
                window.set_icon(icon)?;
            }
            Ok(())
        })
        .manage(Link(Arc::new(Mutex::new(None))))
        .manage(mining::MiningManager::default())
        .invoke_handler(tauri::generate_handler![
            ports,
            request,
            disconnect,
            mining::mining_start,
            mining::mining_stop,
            mining::mining_status,
            mining_profile::mining_profile_load,
            mining_profile::mining_profile_save,
            mining_profile::mining_profile_clear
        ])
        .run(tauri::generate_context!())
        .expect("Falha ao iniciar");
}
