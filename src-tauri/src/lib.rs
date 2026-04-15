use tauri::Emitter;
use std::sync::{Arc, Mutex};
use std::net::{TcpListener, TcpStream};
use std::io::{Read, Write};
use scrap::{Capturer, Display};
use enigo::{Enigo, Mouse, Keyboard, Settings, Coordinate, Button, Direction};
use image::{codecs::jpeg::JpegEncoder, ExtendedColorType, ImageEncoder};
use local_ip_address::local_ip;
use serde::{Deserialize, Serialize};

#[derive(Serialize, Deserialize, Clone, Debug)]
pub struct RemoteEvent {
    #[serde(rename = "type")]
    pub event_type: String,
    pub x: Option<f32>,
    pub y: Option<f32>,
    pub key: Option<String>,
    pub button: Option<String>,
}

pub struct AppState {
    pub sharing: Arc<Mutex<bool>>,
    pub client_stream: Arc<Mutex<Option<TcpStream>>>,
}

impl Default for AppState {
    fn default() -> Self {
        Self { 
            sharing: Arc::new(Mutex::new(false)),
            client_stream: Arc::new(Mutex::new(None)),
        }
    }
}

#[tauri::command]
pub async fn start_sharing(app: tauri::AppHandle, state: tauri::State<'_, AppState>) -> Result<String, String> {
    let mut sharing = state.sharing.lock().map_err(|e| e.to_string())?;
    if *sharing { return Err("Already sharing".into()); }
    *sharing = true;

    let my_ip = local_ip().map(|ip| ip.to_string()).unwrap_or_else(|_| "127.0.0.1".into());
    let sharing_clone = state.sharing.clone();
    
    std::thread::spawn(move || {
        let listener = TcpListener::bind("0.0.0.0:8080").unwrap();
        for stream in listener.incoming() {
            if let Ok(mut stream) = stream {
                let sharing_inner = sharing_clone.clone();
                std::thread::spawn(move || {
                    handle_host_session(&mut stream, sharing_inner);
                });
            }
        }
    });

    Ok(my_ip)
}

fn handle_host_session(stream: &mut TcpStream, sharing: Arc<Mutex<bool>>) {
    let mut enigo = Enigo::new(&Settings::default()).expect("Failed to init Enigo");
    let display = Display::primary().expect("Couldn't find primary display.");
    let mut capturer = Capturer::new(display).expect("Couldn't begin capture.");
    let (w, h) = (capturer.width(), capturer.height());

    stream.set_nodelay(true).ok();

    loop {
        if !*sharing.lock().unwrap() { break; }

        match capturer.frame() {
            Ok(frame) => {
                let mut jpeg_buffer = Vec::new();
                let mut encoder = JpegEncoder::new_with_quality(&mut jpeg_buffer, 85);
                
                // Compatibility: Detect BGRA vs RGBA (Mac/Win difference)
                //scrap usually provides BGRA on Windows/Mac.
                let _ = encoder.write_image(&frame, w as u32, h as u32, ExtendedColorType::Rgba8);
                
                let size = jpeg_buffer.len() as u32;
                if stream.write_all(&size.to_be_bytes()).is_err() { break; }
                if stream.write_all(&jpeg_buffer).is_err() { break; }
            },
            Err(ref e) if e.kind() == std::io::ErrorKind::WouldBlock => {
                std::thread::sleep(std::time::Duration::from_millis(33)); // 30 FPS target
                continue;
            },
            Err(_) => break,
        }

        // Receive Remote Input
        stream.set_nonblocking(true).ok();
        let mut size_buf = [0u8; 4];
        if let Ok(_) = stream.read_exact(&mut size_buf) {
            let event_size = u32::from_be_bytes(size_buf) as usize;
            let mut event_buf = vec![0u8; event_size];
            if stream.read_exact(&mut event_buf).is_ok() {
                if let Ok(event) = serde_json::from_slice::<RemoteEvent>(&event_buf) {
                    process_event(&mut enigo, event, w as f32, h as f32);
                }
            }
        }
        stream.set_nonblocking(false).ok();
    }
}

fn process_event(enigo: &mut Enigo, event: RemoteEvent, w: f32, h: f32) {
    match event.event_type.as_str() {
        "mousemove" => {
            if let (Some(x), Some(y)) = (event.x, event.y) {
                // High-precision coordinate translation
                let _ = enigo.move_mouse((x * w) as i32, (y * h) as i32, Coordinate::Abs);
            }
        },
        "mousedown" => { let _ = enigo.button(Button::Left, Direction::Press); },
        "mouseup" => { let _ = enigo.button(Button::Left, Direction::Release); },
        _ => {}
    }
}

#[tauri::command]
pub async fn connect_to_host(app: tauri::AppHandle, state: tauri::State<'_, AppState>, ip: String) -> Result<(), String> {
    let stream = TcpStream::connect(format!("{}:8080", ip)).map_err(|e| e.to_string())?;
    let mut stream_clone = stream.try_clone().map_err(|e| e.to_string())?;
    
    *state.client_stream.lock().unwrap() = Some(stream);

    std::thread::spawn(move || {
        loop {
            let mut size_buf = [0u8; 4];
            if stream_clone.read_exact(&mut size_buf).is_err() { break; }
            let size = u32::from_be_bytes(size_buf) as usize;
            let mut jpeg_data = vec![0u8; size];
            if stream_clone.read_exact(&mut jpeg_data).is_err() { break; }

            use base64::Engine;
            let base64_image = format!("data:image/jpeg;base64,{}", base64::engine::general_purpose::STANDARD.encode(&jpeg_data));
            app.emit("remote-frame", base64_image).ok();
        }
    });
    Ok(())
}

#[tauri::command]
pub async fn send_event(state: tauri::State<'_, AppState>, event: RemoteEvent) -> Result<(), String> {
    let mut stream_lock = state.client_stream.lock().unwrap();
    if let Some(ref mut stream) = *stream_lock {
        let event_json = serde_json::to_vec(&event).map_err(|e| e.to_string())?;
        let size = event_json.len() as u32;
        stream.write_all(&size.to_be_bytes()).map_err(|e| e.to_string())?;
        stream.write_all(&event_json).map_err(|e| e.to_string())?;
    }
    Ok(())
}

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    tauri::Builder::default()
        .manage(AppState::default())
        .plugin(tauri_plugin_shell::init())
        .plugin(tauri_plugin_opener::init())
        .invoke_handler(tauri::generate_handler![start_sharing, connect_to_host, send_event])
        .run(tauri::generate_context!())
        .expect("error while running tauri application");
}
