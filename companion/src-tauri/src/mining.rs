use super::{request_serial, Link, SerialLink};
use native_tls::TlsConnector;
use num_bigint::BigUint;
use serde_json::{json, Value};
use sha2::{Digest, Sha256};
use std::{
    collections::HashSet,
    io::{ErrorKind, Read, Write},
    net::{TcpStream, ToSocketAddrs},
    sync::{
        atomic::{AtomicBool, Ordering},
        Arc, Mutex,
    },
    thread::{self, JoinHandle},
    time::{Duration, Instant},
};
use url::Url;

type Status = Arc<Mutex<Value>>;
struct Session {
    stop: Arc<AtomicBool>,
    status: Status,
    thread: JoinHandle<()>,
}
#[derive(Clone, Default)]
pub struct MiningManager(Arc<Mutex<Option<Session>>>);
fn update(status: &Status, value: Value) {
    if let Ok(mut s) = status.lock() {
        if let (Some(dst), Some(src)) = (s.as_object_mut(), value.as_object()) {
            for (k, v) in src {
                dst.insert(k.clone(), v.clone());
            }
        }
    }
}
pub fn stop_session(manager: &MiningManager) -> Result<(), String> {
    let mut g = manager.0.lock().map_err(|e| e.to_string())?;
    if let Some(s) = g.take() {
        s.stop.store(true, Ordering::Release);
        let _ = s.thread.join();
    }
    Ok(())
}
#[tauri::command]
pub async fn mining_stop(manager: tauri::State<'_, MiningManager>) -> Result<(), String> {
    let m = manager.inner().clone();
    tauri::async_runtime::spawn_blocking(move || stop_session(&m))
        .await
        .map_err(|e| e.to_string())?
}
#[tauri::command]
pub fn mining_status(manager: tauri::State<'_, MiningManager>) -> Result<Value, String> {
    let g = manager.0.lock().map_err(|e| e.to_string())?;
    if let Some(s) = g.as_ref() {
        return s
            .status
            .lock()
            .map(|v| v.clone())
            .map_err(|e| e.to_string());
    }
    Ok(json!({"state":"stopped","rate":0,"accepted":0,"rejected":0}))
}
#[tauri::command]
pub async fn mining_start(
    manager: tauri::State<'_, MiningManager>,
    link: tauri::State<'_, Link>,
    port: String,
    pool: String,
    user: String,
    password: String,
) -> Result<(), String> {
    let m = manager.inner().clone();
    let link = link.0.clone();
    tauri::async_runtime::spawn_blocking(move||{
  let url=parse_pool(&pool)?;
  if user.trim().is_empty() || user.len()>256 || password.len()>256 {return Err("Informe o identificador da pool.".into());}
  {let l=link.lock().map_err(|e|e.to_string())?;
   if l.as_ref().map(|x|x.0.as_str())!=Some(port.as_str()) {return Err("Conecte a LilyGO primeiro.".into());}}
  let mut g=m.0.lock().map_err(|e|e.to_string())?;
  if g.as_ref().is_some_and(|s|!s.thread.is_finished()) {return Err("A mineração já está ativa.".into());}
  if let Some(old)=g.take(){let _=old.thread.join();}
  let stop=Arc::new(AtomicBool::new(false));
  let status=Arc::new(Mutex::new(json!({"state":"connecting","rate":0,"accepted":0,"rejected":0,"temperature":null,"error":null})));
  let tstop=stop.clone();let ts=status.clone();
  let handle=thread::spawn(move||{
   let result=run(&link,&port,&url,&user,&password,&tstop,&ts);
   let _=board(&link,&port,"MINING_STOP",json!({}));
   if tstop.load(Ordering::Acquire) {update(&ts,json!({"state":"stopped","rate":0}));}
   else if let Err(e)=result {update(&ts,json!({"state":"error","rate":0,"error":e}));}
   else {update(&ts,json!({"state":"stopped","rate":0}));}
  });
  *g=Some(Session{stop,status,thread:handle});Ok(())
 }).await.map_err(|e|e.to_string())?
}
pub(crate) fn parse_pool(s: &str) -> Result<Url, String> {
    let u = Url::parse(s.trim()).map_err(|_| "URL da pool inválida.")?;
    if !matches!(u.scheme(), "stratum+ssl" | "stratum+tls" | "stratum+tcp")
        || u.host_str().is_none()
        || u.port().is_none()
        || !u.username().is_empty()
        || u.password().is_some()
        || !matches!(u.path(), "" | "/")
        || u.query().is_some()
        || u.fragment().is_some()
    {
        return Err("Use stratum+tls://servidor:porta ou stratum+tcp://servidor:porta.".into());
    }
    Ok(u)
}
fn board(link: &SerialLink, port: &str, command: &str, payload: Value) -> Result<Value, String> {
    let r = request_serial(link.clone(), port.into(), command.into(), payload)?;
    if r["success"] != true {
        return Err(r["error"]
            .as_str()
            .unwrap_or("Comando recusado pela placa.")
            .into());
    }
    Ok(r["data"].clone())
}
fn sha256d(data: &[u8]) -> Vec<u8> {
    Sha256::digest(Sha256::digest(data)).to_vec()
}
fn bytes(s: &str, len: Option<usize>) -> Result<Vec<u8>, String> {
    let b = hex::decode(s).map_err(|_| "Hexadecimal inválido da pool.")?;
    if len.is_some_and(|n| b.len() != n) {
        return Err("Tamanho inválido no trabalho da pool.".into());
    }
    Ok(b)
}
fn text(v: &Value) -> Result<&str, String> {
    v.as_str()
        .ok_or_else(|| "Resposta inválida da pool.".into())
}
fn target(d: &Value) -> Result<Vec<u8>, String> {
    let s = d.as_number().ok_or("Dificuldade inválida.")?.to_string();
    let (m, e) = match s.split_once(['e', 'E']) {
        Some((m, e)) => (m, e.parse::<i32>().map_err(|_| "Dificuldade inválida.")?),
        None => (s.as_str(), 0),
    };
    let (w, f) = m.split_once('.').unwrap_or((m, ""));
    let scale = f.len() as i32 - e;
    if scale.abs() > 40 || w.len() + f.len() > 50 {
        return Err("Dificuldade fora do limite.".into());
    }
    let num =
        BigUint::parse_bytes(format!("{w}{f}").as_bytes(), 10).ok_or("Dificuldade inválida.")?;
    if num == BigUint::from(0u8) {
        return Err("Dificuldade inválida.".into());
    }
    let ten = BigUint::from(10u8);
    let diff = BigUint::from(0xffffu32) << 208usize;
    let val = if scale >= 0 {
        diff * ten.pow(scale as u32) / num
    } else {
        diff / (num * ten.pow((-scale) as u32))
    };
    let raw = val.to_bytes_be();
    if raw.is_empty() {
        return Err("Dificuldade excessiva.".into());
    }
    if raw.len() > 32 {
        return Ok(vec![255; 32]);
    }
    let mut out = vec![0; 32];
    out[32 - raw.len()..].copy_from_slice(&raw);
    Ok(out)
}
#[derive(Clone)]
struct Job {
    id: String,
    time: String,
    header: Vec<u8>,
    extra: String,
    target: Vec<u8>,
}
fn make_job(params: &Value, extra1: &str, extra2: &str, d: &Value) -> Result<Job, String> {
    let p = params
        .as_array()
        .filter(|p| p.len() >= 9)
        .ok_or("Trabalho inválido.")?;
    let coin = bytes(
        &format!("{}{}{}{}", text(&p[2])?, extra1, extra2, text(&p[3])?),
        None,
    )?;
    let mut root = sha256d(&coin);
    for b in p[4].as_array().ok_or("Merkle inválida.")? {
        root.extend(bytes(text(b)?, Some(32))?);
        root = sha256d(&root);
    }
    let mut header = bytes(text(&p[5])?, Some(4))?;
    header.reverse();
    let mut prev = bytes(text(&p[1])?, Some(32))?;
    for w in prev.chunks_exact_mut(4) {
        w.reverse();
    }
    let mut time = bytes(text(&p[7])?, Some(4))?;
    time.reverse();
    let mut bits = bytes(text(&p[6])?, Some(4))?;
    bits.reverse();
    header.extend(prev);
    header.extend(root);
    header.extend(time);
    header.extend(bits);
    header.extend([0; 4]);
    Ok(Job {
        id: text(&p[0])?.into(),
        time: text(&p[7])?.into(),
        header,
        extra: extra2.into(),
        target: target(d)?,
    })
}
trait Connection: Read + Write {}
impl<T: Read + Write> Connection for T {}
fn send(s: &mut dyn Connection, id: u64, method: &str, params: Value) -> Result<(), String> {
    let msg = format!("{}\n", json!({"id":id,"method":method,"params":params}));
    s.write_all(msg.as_bytes())
        .map_err(|_| "Falha ao enviar dados à pool.".into())
}
fn connect(u: &Url) -> Result<Box<dyn Connection>, String> {
    let host = u.host_str().ok_or("Servidor inválido.")?;
    let port = u.port().ok_or("Porta inválida.")?;
    let addrs = (host, port)
        .to_socket_addrs()
        .map_err(|e| format!("Não foi possível localizar {host}: {e}"))?;
    let mut stream = None;
    let mut last_error = None;
    for a in addrs {
        match TcpStream::connect_timeout(&a, Duration::from_secs(8)) {
            Ok(s) => {
                stream = Some(s);
                break;
            }
            Err(e) => last_error = Some(e),
        }
    }
    let s = stream.ok_or_else(|| match last_error {
        Some(e) => format!("Sem conexão TCP com {host}:{port}: {e}"),
        None => format!("Nenhum endereço de rede foi encontrado para {host}:{port}."),
    })?;
    s.set_read_timeout(Some(Duration::from_secs(8)))
        .map_err(|e| e.to_string())?;
    s.set_write_timeout(Some(Duration::from_secs(8)))
        .map_err(|e| e.to_string())?;
    if matches!(u.scheme(), "stratum+ssl" | "stratum+tls") {
        let tls = TlsConnector::new().map_err(|_| "Falha ao iniciar TLS.")?;
        let secure = tls
            .connect(host, s)
            .map_err(|_| "Falha na conexão TLS com a pool.")?;
        secure
            .get_ref()
            .set_read_timeout(Some(Duration::from_millis(250)))
            .map_err(|e| e.to_string())?;
        Ok(Box::new(secure))
    } else {
        s.set_read_timeout(Some(Duration::from_millis(250)))
            .map_err(|e| e.to_string())?;
        Ok(Box::new(s))
    }
}
fn start_board(link: &SerialLink, port: &str, j: &Job, nonce: u32) -> Result<(), String> {
    board(
        link,
        port,
        "MINING_JOB",
        json!({"header":hex::encode(&j.header),"target":hex::encode(&j.target),"nonce":nonce}),
    )?;
    Ok(())
}
fn run(
    link: &SerialLink,
    port: &str,
    url: &Url,
    user: &str,
    password: &str,
    stop: &AtomicBool,
    status: &Status,
) -> Result<(), String> {
    let mut stream = connect(url)?;
    if stop.load(Ordering::Acquire) {
        return Ok(());
    }
    send(
        &mut *stream,
        1,
        "mining.subscribe",
        json!(["NerdMinerV2/1.8.3"]),
    )?;
    send(&mut *stream, 2, "mining.authorize", json!([user, password]))?;
    let mut extra1 = None::<String>;
    let mut size = 0usize;
    let mut counter = 0u64;
    let mut difficulty = json!(1);
    let mut authorized = false;
    let mut waiting = None::<Value>;
    let mut job = None::<Job>;
    let mut pending = HashSet::<u64>::new();
    let mut seq = 3u64;
    let (mut accepted, mut rejected) = (0u64, 0u64);
    let mut buf = Vec::<u8>::new();
    let mut chunk = [0u8; 8192];
    let mut next_status = Instant::now();
    let mut previous = None::<(u32, u32)>;
    let started = Instant::now();
    while !stop.load(Ordering::Acquire) {
        if !authorized && started.elapsed() > Duration::from_secs(20) {
            return Err("A pool não autorizou a conexão no prazo.".into());
        }
        match stream.read(&mut chunk) {
            Ok(0) => return Err("A pool encerrou a conexão.".into()),
            Ok(n) => {
                buf.extend_from_slice(&chunk[..n]);
                if buf.len() > 1_000_000 {
                    return Err("Mensagem da pool muito grande.".into());
                }
            }
            Err(e)
                if matches!(
                    e.kind(),
                    ErrorKind::TimedOut | ErrorKind::WouldBlock | ErrorKind::Interrupted
                ) =>
            {
                ()
            }
            Err(_) => return Err("A conexão com a pool foi interrompida.".into()),
        }
        while let Some(end) = buf.iter().position(|b| *b == b'\n') {
            let line: Vec<u8> = buf.drain(..=end).collect();
            if line.iter().all(|b| b.is_ascii_whitespace()) {
                continue;
            }
            let msg: Value =
                serde_json::from_slice(&line).map_err(|_| "Resposta inválida da pool.")?;
            let id = msg["id"].as_u64();
            if id == Some(1) {
                let r = &msg["result"];
                if !r.is_array() || !msg["error"].is_null() {
                    let detail = r.as_str().or_else(|| msg["error"]["message"].as_str())
                        .unwrap_or("formato Stratum recusado");
                    return Err(format!("A pool recusou o identificador do minerador: {detail}"));
                }
                let e = text(&r[1])?;
                bytes(e, None)?;
                size = r[2]
                    .as_u64()
                    .filter(|n| (1..=16).contains(n))
                    .ok_or("Extranonce inválido.")? as usize;
                extra1 = Some(e.into());
            } else if id == Some(2) {
                if msg["result"] != true {
                    return Err("A pool recusou o identificador.".into());
                }
                authorized = true;
            } else if id.is_some_and(|n| pending.remove(&n)) {
                let ok = msg["result"] == true && msg["error"].is_null();
                if ok {
                    accepted += 1;
                } else {
                    rejected += 1;
                }
                let _ = board(link, port, "REPORT_SHARE", json!({"accepted":ok}));
            } else {
                match msg["method"].as_str().unwrap_or("") {
                    "mining.set_difficulty" => {
                        difficulty = msg["params"][0].clone();
                        target(&difficulty)?;
                    }
                    "mining.set_extranonce" => {
                        let e = text(&msg["params"][0])?;
                        bytes(e, None)?;
                        size = msg["params"][1]
                            .as_u64()
                            .filter(|n| (1..=16).contains(n))
                            .ok_or("Extranonce inválido.")? as usize;
                        extra1 = Some(e.into());
                    }
                    "mining.notify" => {
                        waiting = Some(msg["params"].clone());
                    }
                    _ => (),
                }
            }
        }
        if authorized && extra1.is_some() && waiting.is_some() {
            let params = waiting.take().unwrap();
            let raw = counter.to_be_bytes();
            let mut extra = vec![0u8; size];
            let n = size.min(8);
            extra[size - n..].copy_from_slice(&raw[8 - n..]);
            counter = counter.wrapping_add(1);
            let j = make_job(
                &params,
                extra1.as_ref().unwrap(),
                &hex::encode(extra),
                &difficulty,
            )?;
            start_board(link, port, &j, 0)?;
            job = Some(j);
            update(status, json!({"state":"mining","error":null}));
        }
        if Instant::now() >= next_status {
            let s = board(link, port, "MINING_STATUS", json!({}))?;
            let count = s["hashes"].as_u64().unwrap_or(0) as u32;
            let ms = s["uptimeMs"].as_u64().unwrap_or(0) as u32;
            let rate = previous
                .map(|(c, t)| {
                    let dt = ms.wrapping_sub(t);
                    if dt == 0 {
                        0
                    } else {
                        u64::from(count.wrapping_sub(c)) * 1000 / u64::from(dt)
                    }
                })
                .unwrap_or(0);
            previous = Some((count, ms));
            update(
                status,
                json!({"rate":rate,"temperature":s["temperature"],"thermal":s["thermalPause"],"accepted":accepted,"rejected":rejected,"difficulty":difficulty,"sessionMs":started.elapsed().as_millis() as u64}),
            );
            if let Some(j) = job.as_ref() {
                let next = s["nextNonce"].as_u64().unwrap_or(0) as u32;
                if s["found"] == true {
                    let nonce = s["nonce"].as_u64().ok_or("Nonce inválido.")? as u32;
                    let mut candidate = j.header.clone();
                    candidate[76..80].copy_from_slice(&nonce.to_le_bytes());
                    let mut digest = sha256d(&candidate);
                    digest.reverse();
                    if digest <= j.target {
                        send(
                            &mut *stream,
                            seq,
                            "mining.submit",
                            json!([user, j.id, j.extra, j.time, format!("{nonce:08x}")]),
                        )?;
                        pending.insert(seq);
                        seq += 1;
                    }
                    if next == u32::MAX {
                        return Err("Faixa de nonces esgotada. Reinicie a mineração.".into());
                    }
                    start_board(link, port, j, next)?;
                } else if s["active"] != true && s["thermalPause"] != true {
                    if next == u32::MAX {
                        return Err("Faixa de nonces esgotada. Reinicie a mineração.".into());
                    }
                    start_board(link, port, j, next)?;
                }
            }
            next_status = Instant::now() + Duration::from_secs(2);
        }
    }
    Ok(())
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "Requires a connected LilyGO and INFINITE_DUNGEON_TEST_PORT"]
    fn local_pool_and_board_share_one_serial_connection() {
        use std::{
            io::{BufRead, BufReader},
            net::TcpListener,
        };
        let port = std::env::var("INFINITE_DUNGEON_TEST_PORT").expect("Set test port");
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let address = listener.local_addr().unwrap();
        let server = thread::spawn(move || {
            let (mut socket, _) = listener.accept().unwrap();
            let mut reader = BufReader::new(socket.try_clone().unwrap());
            let mut line = String::new();
            for _ in 0..2 {
                line.clear();
                reader.read_line(&mut line).unwrap();
            }
            let notify = json!([
                "test",
                "00".repeat(32),
                "01",
                "02",
                [],
                "20000000",
                "1d00ffff",
                "12345678",
                true
            ]);
            let messages = [
                json!({"id":1,"result":[[],"01",4],"error":null}),
                json!({"id":2,"result":true,"error":null}),
                json!({"id":null,"method":"mining.set_difficulty","params":[65536]}),
                json!({"id":null,"method":"mining.notify","params":notify}),
            ];
            for message in messages {
                writeln!(socket, "{}", message).unwrap();
            }
            let _ = reader.read_line(&mut line);
        });
        let link = Arc::new(Mutex::new(None));
        let status = Arc::new(Mutex::new(json!({"state":"connecting"})));
        let stop = Arc::new(AtomicBool::new(false));
        let (l, s, t, p) = (link.clone(), status.clone(), stop.clone(), port.clone());
        let worker = thread::spawn(move || {
            run(
                &l,
                &p,
                &Url::parse(&format!("stratum+tcp://{address}")).unwrap(),
                "test",
                "x",
                &t,
                &s,
            )
        });
        let deadline = Instant::now() + Duration::from_secs(45);
        let mut rate = 0;
        while Instant::now() < deadline && !worker.is_finished() {
            thread::sleep(Duration::from_millis(500));
            rate = status.lock().unwrap()["rate"].as_u64().unwrap_or(0);
            if rate > 0 {
                break;
            }
        }
        // A game request must still work while the worker owns the same serial link.
        let game = request_serial(link.clone(), port.clone(), "GET_STATUS".into(), json!({}));
        stop.store(true, Ordering::Release);
        let result = worker.join().unwrap();
        let _ = board(&link, &port, "MINING_STOP", json!({}));
        let _ = server.join();
        assert!(result.is_ok(), "{result:?}");
        assert!(game.unwrap()["success"] == true);
        assert!(rate > 0, "No board hashes observed");
        println!("Local pool and game both responded; board rate {rate} H/s");
    }
    #[test]
    fn targets() {
        assert_eq!(
            hex::encode(target(&json!(1)).unwrap()),
            "00000000ffff0000000000000000000000000000000000000000000000000000"
        );
        let half = BigUint::from_bytes_be(&target(&json!(1)).unwrap()) / BigUint::from(2u8);
        assert_eq!(BigUint::from_bytes_be(&target(&json!(2)).unwrap()), half);
        assert!(target(&json!(0)).is_err());
        assert!(parse_pool("stratum+ssl://example.com:443").is_ok());
        assert!(parse_pool("stratum+tls://example.com:443").is_ok());
        assert!(parse_pool("https://example.com").is_err());
    }
    #[test]
    fn header() {
        let prev = hex::encode((0u8..32).collect::<Vec<_>>());
        let j = make_job(
            &json!([
                "id",
                prev,
                "01",
                "02",
                [],
                "20000000",
                "1d00ffff",
                "12345678",
                true
            ]),
            "03",
            "04",
            &json!(1),
        )
        .unwrap();
        assert_eq!(j.header.len(), 80);
        assert_eq!(&j.header[..8], &[0, 0, 0, 32, 3, 2, 1, 0]);
        assert_eq!(&j.header[36..68], sha256d(&[1, 3, 4, 2]));
        assert_eq!(hex::encode(&j.header[68..]), "78563412ffff001d00000000");
    }
}
