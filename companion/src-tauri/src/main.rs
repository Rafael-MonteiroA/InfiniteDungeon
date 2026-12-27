#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
use std::{io::{Read,Write},sync::{Arc,Mutex},time::{Duration,Instant}};
use serde_json::{Value,json};
type SerialLink=Arc<Mutex<Option<(String,Box<dyn serialport::SerialPort>)>>>;
struct Link(SerialLink);
#[tauri::command]
fn ports()->Result<Vec<String>,String> {
 serialport::available_ports().map(|p|p.into_iter().map(|x|x.port_name).collect()).map_err(|e|e.to_string())
}
#[tauri::command]
async fn disconnect(link:tauri::State<'_,Link>)->Result<(),String> {
 let link=link.0.clone();
 tauri::async_runtime::spawn_blocking(move || {
  *link.lock().map_err(|e|e.to_string())?=None; Ok(())
 }).await.map_err(|e|e.to_string())?
}
#[tauri::command]
async fn request(link:tauri::State<'_,Link>,port:String,command:String,payload:Value)->Result<Value,String> {
 let link=link.0.clone();
 tauri::async_runtime::spawn_blocking(move || request_serial(link,port,command,payload)).await.map_err(|e|e.to_string())?
}
fn request_serial(link:SerialLink,port:String,command:String,payload:Value)->Result<Value,String> {
 let mut guard=link.lock().map_err(|e|e.to_string())?;
 if guard.as_ref().map(|x|x.0.as_str())!=Some(port.as_str()) {
  *guard=None;
  let p=serialport::new(&port,115200).timeout(Duration::from_millis(100)).open().map_err(|e|e.to_string())?;
  *guard=Some((port,p));
 }
 let result=(|| {
  let p=&mut guard.as_mut().unwrap().1;
  let msg=json!({"type":command,"requestId":1,"payload":payload}).to_string()+"\n";
  p.write_all(msg.as_bytes()).map_err(|e|e.to_string())?;
  let end=Instant::now()+Duration::from_secs(4); let mut line=Vec::new(); let mut b=[0u8;1];
  while Instant::now()<end {
   match p.read(&mut b) {
    Ok(1) if b[0]==b'\n' => {
     if let Ok(v)=serde_json::from_slice::<Value>(&line) {
      if v["type"]=="RESPONSE" && v["requestId"]==1 { return Ok(v); }
     } line.clear();
    },
    Ok(1) => { if line.len()<16384 {line.push(b[0]);} else {return Err("Resposta muito longa".into());} },
    Ok(_) => (),
    Err(e) if e.kind()==std::io::ErrorKind::TimedOut => (),
    Err(e) => return Err(e.to_string()),
   }
  }
  Err("Tempo de resposta esgotado".into())
 })();
 if result.is_err() { *guard=None; } result
}
fn main() {
 tauri::Builder::default().manage(Link(Arc::new(Mutex::new(None))))
 .invoke_handler(tauri::generate_handler![ports,request,disconnect])
 .run(tauri::generate_context!()).expect("Falha ao iniciar");
}