use serde_json::{json, Value};
use std::{fs, path::PathBuf};
use tauri::Manager;

fn profile_path(app: &tauri::AppHandle) -> Result<PathBuf, String> {
    app.path()
        .app_local_data_dir()
        .map(|dir| dir.join("mining-profile.dpapi"))
        .map_err(|_| "Não foi possível localizar a pasta de dados do aplicativo.".into())
}

fn profile(pool: String, user: String, password: String) -> Result<Value, String> {
    let pool = pool.trim().to_owned();
    let user = user.trim().to_owned();
    if pool.is_empty() || pool.len() > 2048 || user.is_empty() || user.len() > 256 || password.len() > 256 {
        return Err("Informe a URL da pool e o identificador da conta.".into());
    }
    crate::mining::parse_pool(&pool)?;
    Ok(json!({"pool": pool, "user": user, "password": password}))
}

#[cfg(windows)]
mod protection {
    use std::{ffi::c_void, ptr, slice};

    #[repr(C)]
    struct Blob {
        size: u32,
        data: *mut u8,
    }

    #[link(name = "crypt32")]
    extern "system" {
        fn CryptProtectData(input: *const Blob, description: *const u16,
            entropy: *const Blob, reserved: *mut c_void, prompt: *mut c_void,
            flags: u32, output: *mut Blob) -> i32;
        fn CryptUnprotectData(input: *const Blob, description: *mut *mut u16,
            entropy: *const Blob, reserved: *mut c_void, prompt: *mut c_void,
            flags: u32, output: *mut Blob) -> i32;
    }
    #[link(name = "kernel32")]
    extern "system" {
        fn LocalFree(memory: *mut c_void) -> *mut c_void;
    }

    pub fn transform(bytes: &[u8], encrypt: bool) -> Result<Vec<u8>, String> {
        let size = u32::try_from(bytes.len()).map_err(|_| "Dados muito grandes.")?;
        let input = Blob { size, data: bytes.as_ptr() as *mut u8 };
        let mut output = Blob { size: 0, data: ptr::null_mut() };
        // DPAPI uses the current Windows user. Disallow interactive prompts.
        let ok = unsafe {
            if encrypt {
                CryptProtectData(&input, ptr::null(), ptr::null(), ptr::null_mut(),
                    ptr::null_mut(), 1, &mut output)
            } else {
                CryptUnprotectData(&input, ptr::null_mut(), ptr::null(), ptr::null_mut(),
                    ptr::null_mut(), 1, &mut output)
            }
        };
        if ok == 0 || output.data.is_null() {
            return Err("O Windows não conseguiu proteger ou recuperar os dados de mineração.".into());
        }
        let result = unsafe {
            let bytes = slice::from_raw_parts(output.data, output.size as usize).to_vec();
            LocalFree(output.data.cast());
            bytes
        };
        Ok(result)
    }
}

#[cfg(not(windows))]
mod protection {
    pub fn transform(_: &[u8], _: bool) -> Result<Vec<u8>, String> {
        Err("O armazenamento protegido está disponível no Windows.".into())
    }
}

#[tauri::command]
pub fn mining_profile_load(app: tauri::AppHandle) -> Result<Option<Value>, String> {
    let path = profile_path(&app)?;
    let metadata = match fs::metadata(&path) {
        Ok(metadata) => metadata,
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => return Ok(None),
        Err(_) => return Err("Não foi possível acessar os dados salvos.".into()),
    };
    if metadata.len() > 16384 {
        return Err("O arquivo de mineração salvo é inválido.".into());
    }
    let encrypted = fs::read(path).map_err(|_| "Não foi possível ler os dados salvos.")?;
    let bytes = protection::transform(&encrypted, false)?;
    let value: Value = serde_json::from_slice(&bytes).map_err(|_| "Os dados salvos são inválidos.")?;
    let pool = value["pool"].as_str().ok_or("Dados salvos inválidos.")?;
    let user = value["user"].as_str().ok_or("Dados salvos inválidos.")?;
    let password = value["password"].as_str().ok_or("Dados salvos inválidos.")?;
    profile(pool.into(), user.into(), password.into()).map(Some)
}

#[tauri::command]
pub fn mining_profile_save(app: tauri::AppHandle, pool: String, user: String, password: String) -> Result<(), String> {
    let value = profile(pool, user, password)?;
    let bytes = serde_json::to_vec(&value).map_err(|_| "Falha ao preparar os dados.")?;
    let encrypted = protection::transform(&bytes, true)?;
    let path = profile_path(&app)?;
    let dir = path.parent().ok_or("Pasta de dados inválida.")?;
    fs::create_dir_all(dir).map_err(|_| "Não foi possível criar a pasta de dados.")?;
    let temporary = path.with_extension("dpapi.tmp");
    fs::write(&temporary, encrypted).map_err(|_| "Não foi possível salvar os dados protegidos.")?;
    fs::rename(&temporary, &path).map_err(|_| "Não foi possível substituir os dados salvos.")?;
    Ok(())
}

#[tauri::command]
pub fn mining_profile_clear(app: tauri::AppHandle) -> Result<(), String> {
    match fs::remove_file(profile_path(&app)?) {
        Ok(()) => Ok(()),
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(()),
        Err(_) => Err("Não foi possível apagar os dados salvos.".into()),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn validates_and_trims_profile() {
        let value = profile(" stratum+ssl://example.com:443 ".into(), " worker ".into(), "x".into()).unwrap();
        assert_eq!(value["user"], "worker");
        assert!(profile("https://example.com".into(), "worker".into(), "x".into()).is_err());
        assert!(profile("stratum+ssl://example.com:443".into(), "".into(), "x".into()).is_err());
    }

    #[cfg(windows)]
    #[test]
    fn dpapi_round_trip() {
        let original = b"test worker password";
        let encrypted = protection::transform(original, true).unwrap();
        assert_ne!(encrypted, original);
        assert_eq!(protection::transform(&encrypted, false).unwrap(), original);
        assert!(protection::transform(b"invalid", false).is_err());
    }
}
